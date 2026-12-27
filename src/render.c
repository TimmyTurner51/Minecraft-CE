#include <graphx.h>
#include <string.h>
#include "render.h"
#include "blocks.h"
#include "options.h"
#include "texture.h"

const int8_t nox[6]={0,0,-1,1,0,0}, noy[6]={1,-1,0,0,0,0}, noz[6]={0,0,0,0,-1,1};
int selectedBlockX, selectedBlockY, selectedBlockZ, selectedFace;
bool hasBestFace;
int16_t sin_table[360],cos_table[360];
static const int16_t quarter[91]={0,18,36,54,71,89,107,125,143,160,178,195,213,230,248,265,282,299,316,333,350,367,384,400,416,433,449,465,481,496,512,527,543,558,573,587,602,616,630,644,658,672,685,698,711,724,737,749,761,773,784,796,807,818,828,839,849,859,868,878,887,896,904,912,920,928,935,943,949,956,962,968,974,979,984,989,994,998,1002,1005,1008,1011,1014,1016,1018,1020,1022,1023,1023,1024,1024};
static const int tangent[61]={14189,14476,14767,15060,15357,15657,15960,16266,16577,16891,17208,17530,17856,18185,18519,18858,19201,19549,19901,20259,20622,20990,21364,21743,22128,22520,22917,23322,23733,24151,24576,25009,25449,25898,26355,26820,27294,27778,28271,28775,29289,29813,30349,30896,31456,32028,32613,33213,33826,34454,35098,35758,36435,37130,37844,38577,39330,40104,40901,41722,42567};
void init_trig_tables(void){
    for(int i=0;i<360;i++){
        int j=i%180;
        int v=quarter[j>90?180-j:j];
        sin_table[i]=i>=180?-v:v;
    }
    for(int i=0;i<360;i++) cos_table[i]=sin_table[(i+90)%360];
}

typedef struct __attribute__((packed)) {
    int first, delta, stride;
    uint8_t mag, neg, frac, face, pad[3];
} axis_t;
_Static_assert(sizeof(axis_t)==16,"DDA stride must be 16");
// Horizontal directions carry their sign in bit zero of the face index.
typedef struct __attribute__((packed)) {
    int first,delta,stride;
    uint8_t mag,face,frac;
} horizontal_t;
_Static_assert(sizeof(horizontal_t)==12,"horizontal stride");
// Max length at 120 degrees FOV is sqrt(96^2+166.3^2+124.8^2)<230.
// Include rounding margin. Keep refresh.asm and both biased bases in
// render_core.asm in sync: (256-232)*sizeof(horizontal_t) = 288.
#define MAX_DIR 232
horizontal_t xs[2*MAX_DIR+1],zs[2*MAX_DIR+1];


static int reciprocal[256];
static int oldFrac[2]={-1,-1};
uint8_t *startCell,*line,*pickCell;
uint8_t pickFace,picking,skyIndex,zoom;
int pickT, pixels, incX, incZ, limitT;
int32_t rx,rz; // fourth byte is zero for the assembler's 24-bit load at +1
struct {axis_t x,y,z;} ray;
extern void cast_row(void);
extern void resolve(void);
static uint8_t samples[2][41*8];
uint8_t *upper,*lower,*dest,reconstruct;

horizontal_t *axisOrigin;
uint8_t fracByte;
extern void refresh_axis(void);
static void setup_axis(horizontal_t *table,int frac,int stride,int face,int axis){
    if(oldFrac[axis]==frac) return;
    bool init=oldFrac[axis]<0;
    oldFrac[axis]=frac;
    if(init){
        for(int i=1;i<=MAX_DIR;i++){
            int delta=reciprocal[i];
            horizontal_t *n=table+MAX_DIR-i, *p=table+MAX_DIR+i;
            n->delta=p->delta=delta;
            n->stride=-stride; p->stride=stride;
            n->mag=p->mag=i;
            n->face=face^1; p->face=face;
        }
    }
    axisOrigin=table+MAX_DIR;
    axisOrigin->frac=fracByte=frac;
    refresh_axis();
    table[MAX_DIR].first=0x600000;
}

// Ground outside the voxel window is visual only. Samples are four
// blocks apart and world anchored. Replace just the entering row/column.
uint8_t relief[32][32], levels[5], haze, maxProbe, emptyRow;
int baseX,baseZ;
static int prevX,prevZ;
static unsigned prevSeed=1000000;
static void point(int i,int k){
    int x=i*4,z=k*4;
    relief[k&31][i&31]=(x < -32768 || x>32767 || z < -32768 || z>32767)
        ? 0 : world_surface(x,z)+1;
}
static void landscape(int x,int z){
    int i=(x+2)>>2,k=(z+2)>>2;
    baseX=(x*64+128)&8191;
    baseZ=(z*64+128)&8191;
    if(prevSeed!=worldSeed || (unsigned)(i-prevX+1)>2 || (unsigned)(k-prevZ+1)>2){
        relief_fill(&relief[0][0],i-16,k-16);
    }else{
        if(i!=prevX)for(int b=k-16;b<k+16;b++)point(i>prevX?i+15:i-16,b);
        if(k!=prevZ)for(int a=i-16;a<i+16;a++)point(a,k>prevZ?k+15:k-16);
    }
    prevSeed=worldSeed;prevX=i;prevZ=k;
}
// The high byte in bounds is a conservative ceiling even after removals.
// Build on a block crossing, then reuse for fractional motion and turns.
uint8_t caps[256], boxes[36], rowFloor;
static uint8_t minCap,maxCap;
uint16_t *boundCenter;
extern void scan_caps(void);
static uint8_t tile(int n){
    return n<-10?0:n<-5?1:n<0?2:n<=5?3:n<=10?4:5;
}
static uint8_t edge(int bin){
    return bin<6?0:bin<10?bin-5:5;
}
static void ceiling(world_t *w){
    boundCenter=w->bounds+15*PAD+15;
    scan_caps();
    for(int j=0;j<editCount;j++){
        edit_t *e=edits+j;
        int dx=e->x-w->x0-14,dz=e->z-w->z0-14;
        if(!e->id || (unsigned)(dx+14)>28 || (unsigned)(dz+14)>28)continue;
        for(int i=dx?tile(dx):2;i<=tile(dx);i++)
            for(int k=dz?tile(dz):2;k<=tile(dz);k++)
                if(e->y>boxes[i*6+k])boxes[i*6+k]=e->y;
    }
    // Maxima of all rectangles from the center to each box.
    for(int x=0;x<6;x++){
        uint8_t *b=boxes+6*x;
        for(int k=1;k>=0;k--)if(b[k]<b[k+1])b[k]=b[k+1];
        for(int k=4;k<6;k++)if(b[k]<b[k-1])b[k]=b[k-1];
    }
    for(int z=0;z<6;z++){
        uint8_t *b=boxes+z;
        for(int i=1;i>=0;i--)if(b[i*6]<b[i*6+6])b[i*6]=b[i*6+6];
        for(int i=4;i<6;i++)if(b[i*6]<b[i*6-6])b[i*6]=b[i*6-6];
    }
    for(int i=0;i<16;i++){
        uint8_t *b=boxes+edge(i)*6,*r=caps+16*i;
        memset(r,b[0],6);
        memcpy(r+6,b+1,4);
        memset(r+10,b[5],6);
    }
    minCap=255;maxCap=0;
    for(int i=0;i<6;i+=5)for(int k=0;k<6;k+=5){
        uint8_t peak=boxes[i*6+k];
        if(peak>maxCap)maxCap=peak;
    }
    for(int i=2;i<=3;i++)for(int k=2;k<=3;k++){
        uint8_t peak=boxes[i*6+k];
        if(peak<minCap)minCap=peak;
    }
    ceilingDirty=false;
}
static int q10(int a,int b){ return (int)(((int32_t)a*b+512)>>10); }
static int offset(int a){ return (256<<8)+128+a; }

bool render_scene(const player_t *p,world_t *w,uint8_t scale,bool refine){
    int x=p->x>>8,zeye=p->z>>8;
    world_follow(w,x,p->y>>8,zeye);
    if(ceilingDirty)ceiling(w);
    landscape(x,zeye);
    baseX+=(p->x&255)>>2;
    baseZ+=(p->z&255)>>2;
    if(!reciprocal[1])for(int i=1;i<=255;i++)reciprocal[i]=(262144+i/2)/i;
    setup_axis(xs,p->x&255,STRIDE_X,FACE_LEFT,0);
    setup_axis(zs,p->z&255,STRIDE_Z,FACE_FRONT,1);
    startCell=w->cells+cell_index(w,x,p->y>>8,zeye);
    reconstruct=scale==8;
    zoom=scale;
    int width=320/zoom,height=240/zoom;
    int yaw=p->yaw,pitch=ANG_IDX(p->pitch);
    int sy=sin_table[yaw],cy=cos_table[yaw];
    int sp=sin_table[pitch],cp=cos_table[pitch];
    // Project onto the camera plane. One unit of forward depth is 96.
    int delta=(tangent[opt_fov_deg-60]*2+width/2)/width;
    incX=q10(delta,cy); incZ=-q10(delta,sy);
    limitT=(262144*opt_render_distance)/96;
    // Max projected component at 90 and 120 degrees is bounded by
    // 96*sqrt(1+tan(FOV/2)^2*(1+0.75^2)), including pitch.
    int farCount=opt_fov_deg<=90?5:opt_fov_deg<=107?4:3;
    int forward=cp*24, lift=sp*24;
    gfx_Wait();
    uint8_t *screen=(uint8_t*)gfx_vbuffer;
    for(int j=0;j<height+(reconstruct!=0);j++){
        if((j&3)==0 && sample_keys() && (refine || clear_pending()))return false;
        int dy=height/2-j;
        int z=forward-q10(dy*delta,sp);
        int y=lift+q10(dy*delta,cp);
        int x0=offset(q10(z,sy)), z0=offset(q10(z,cy));
        // Y is shared across a row. Compute one descriptor in place to save 8 KiB.
        int yd=(offset(y)>>8)-256;
        ray.y.neg=yd<0;
        ray.y.mag=yd<0?-yd:yd;
        ray.y.frac=p->y&255;
        ray.y.stride=yd<0?-1:1;
        ray.y.face=yd<0?FACE_TOP:FACE_BOTTOM;
        int step=reciprocal[ray.y.mag];
        ray.y.delta=step;
        int d=(step>>8)*ray.y.frac+(((step&255)*ray.y.frac+128)>>8);
        ray.y.first=yd==0?0x600000:yd<0?d:step-d;
        if(dy==0){
            // Use exactly the same traversal for the crosshair and editing.
            rowFloor=0;emptyRow=0;pickCell=NULL; picking=1; rx=x0; rz=z0;
            cast_row(); picking=0;
            hasBestFace=pickCell && pickT<21846;
            if(hasBestFace){
                int i=pickCell-w->cells;
                selectedBlockX=w->x0+i/STRIDE_X-1;
                selectedBlockZ=w->z0+(i/STRIDE_Z)%PAD-1;
                selectedBlockY=w->y0+i%STRIDE_Z-1;
                selectedFace=pickFace;
            }
        }
        int shade=(y>>11)+opt_sky-1;
        skyIndex=16+(shade<0?0:shade>11?11:shade);
        // Project ray height once for each distance across the whole row.
        // Each threshold is floor(eye + yd*depth/96) clamped to 0..255.
        int eye=p->y>>3;
        int a=eye+yd*4;
        int b=a+yd*2;
        int c=b+yd*2;
        int d3=c+yd*2;
        int e=d3+yd*2;
        levels[0]=a<0?0:a>>5;
        levels[1]=b<0?0:b>>5;
        levels[2]=c<0?0:c>>5;
        levels[3]=d3<0?0:d3>>5;
        levels[4]=e<0?0:e>>5;
        int count=farCount;
        while(count && levels[count-1]>=59)count--;
        maxProbe=eye<27*32?0:count;

        int floorY=(p->y>>8);
        if(yd<0 && floorY>minCap){
            // Stop as soon as every rectangle needs the full traversal.
            int next=ray.y.first;
            while(next<limitT && floorY>minCap){floorY--; next+=step;}
        }
        rowFloor=floorY;
        emptyRow=floorY<=minCap ? 0 : floorY>maxCap ? 2 : 1;
        haze=eye<27*32 ? 0 : yd<0 ? (yd<-30 ? 160 : yd<-14 ? 161 : yd<-6 ? 162 : 163) : skyIndex;
        rx=x0-incX*(width/2); rz=z0-incZ*(width/2);
        if(reconstruct){
            line=lower=samples[j&1]; pixels=41; cast_row();
            if(!j)continue;
            upper=samples[(j&1)^1]; dest=screen;
            resolve();
            for(int s=1;s<4;s++){
                memcpy(screen+320*s,screen,320);
                memcpy(screen+1280+320*s,screen+1280,320);
            }
            screen+=2560;
            continue;
        }
        line=screen; pixels=width; cast_row();
        for(int s=1;s<zoom;s++)memcpy(screen+320*s,screen,320);
        screen+=320*zoom;
    }
    gfx_SetColor(1);
    gfx_HorizLine(155,120,11);gfx_VertLine(160,115,11);
    gfx_SetColor(255);
    gfx_HorizLine(156,119,9);gfx_VertLine(159,116,9);
    return true;
}
