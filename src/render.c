#include <graphx.h>
#include <string.h>
#include "render.h"
#include "blocks.h"
#include "options.h"
#include "texture.h"

const int8_t nox[6]={0,0,-1,1,0,0}, noy[6]={1,-1,0,0,0,0}, noz[6]={0,0,0,0,-1,1};
int selectedBlockX, selectedBlockY, selectedBlockZ, selectedFace;
bool hasBestFace;

static const int16_t quarter[91]={0,18,36,54,71,89,107,125,143,160,178,195,213,230,248,265,282,299,316,333,350,367,384,400,416,433,449,465,481,496,512,527,543,558,573,587,602,616,630,644,658,672,685,698,711,724,737,749,761,773,784,796,807,818,828,839,849,859,868,878,887,896,904,912,920,928,935,943,949,956,962,968,974,979,984,989,994,998,1002,1005,1008,1011,1014,1016,1018,1020,1022,1023,1023,1024,1024};
static const int tangent[61]={14189,14476,14767,15060,15357,15657,15960,16266,16577,16891,17208,17530,17856,18185,18519,18858,19201,19549,19901,20259,20622,20990,21364,21743,22128,22520,22917,23322,23733,24151,24576,25009,25449,25898,26355,26820,27294,27778,28271,28775,29289,29813,30349,30896,31456,32028,32613,33213,33826,34454,35098,35758,36435,37130,37844,38577,39330,40104,40901,41722,42567};
int sine(int i){
    int j=i>=180?i-180:i;
    int v=quarter[j>90?180-j:j];
    return i>=180?-v:v;
}
int cosine(int i){return sine(i>=270?i-270:i+90);}

typedef struct __attribute__((packed)) {
    int first, delta, stride;
    uint8_t mag, neg, frac, face, pad[3];
} axis_t;
_Static_assert(sizeof(axis_t)==16,"DDA stride must be 16");
// Horizontal directions carry their sign in bit zero of the face index.
typedef struct __attribute__((packed)) {
    int first,delta,stride;
    uint8_t mag,face,frac;
    int after;
    uint8_t reach;
} horizontal_t;
_Static_assert(sizeof(horizontal_t)==16,"horizontal stride");
// Max length at 120 degrees FOV is sqrt(96^2+166.3^2+124.8^2)<230.
// Include rounding margin. Keep refresh.asm and both biased bases in
// render_core.asm in sync: (256-232)*sizeof(horizontal_t) = 384.
#define MAX_DIR 232
horizontal_t xs[2*MAX_DIR+1],zs[2*MAX_DIR+1];


void init_trig_tables(void){
    // The positive X descriptors already hold the entire reciprocal table.
    for(int i=1;i<=MAX_DIR;i++)xs[MAX_DIR+i].delta=(262144+i/2)/i;
}
int launchT;
uint8_t refreshLimit;
static int oldFrac[2]={-1,-1};
uint8_t *startCell,*line,*pickCell;
uint8_t pickFace,picking,skyIndex,zoom;
int pickT, pixels, incX, incZ, limitT;
extern int32_t rx,rz; // fourth byte is zero for the assembler's 24-bit load at +1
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
    static bool initialized[2];
    bool init=!initialized[axis];
    initialized[axis]=true;
    oldFrac[axis]=frac;
    if(init){
        for(int i=1;i<=MAX_DIR;i++){
            int delta=xs[MAX_DIR+i].delta;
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
    table[MAX_DIR].first=table[MAX_DIR].after=0x600000;
    table[MAX_DIR].reach=axis?8:128;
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
static uint8_t minCap,maxCap,editTop;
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
    editTop=0;
    for(int j=0;j<editCount;j++){
        edit_t *e=edits+j;
        int dx=e->x-w->x0-14,dz=e->z-w->z0-14;
        if(!e->id || (unsigned)(dx+14)>28 || (unsigned)(dz+14)>28)continue;
        if(e->y>editTop)editTop=e->y;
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
// The low byte marks occupied layers in a rectangle between the eye
// column and an endpoint. The next byte holds a tail ceiling, then a 24-bit column pointer.
typedef struct __attribute__((packed)){uint8_t mask,top;uint8_t *at;} region_t;
_Static_assert(sizeof(region_t)==5,"region stride");
region_t regions[256];
uint8_t layerMask,tailFloor;
extern void scan_tails(void);
uint8_t *scratch;
static __attribute__((noinline)) void build_tails(void){
    uint8_t tmp[15*58];
    scratch=tmp;
    scan_tails();
}
int afterY,jumpY;
static uint8_t *oldCell;
extern void scan_regions(void);
static void prepare_regions(const world_t *w,int y){
    // Use temporary stack space for the two-pass tail maxima.
    // A placed block higher than the row floor disables that rejection.
    memset(regions,255,sizeof regions);
    if(launchT==16384)build_tails();
    int iy=y-w->y0;
    if(iy<6||iy>=LAYERS-2)return;
    scan_regions();
}
typedef struct {
    int z,after,jump;
    axis_t y;
    uint8_t levels[5],count,mask,haze,lowest;
} row_t;
static row_t rows[31];
static int lastPitch=-1,lastDelta,lastY,lastDistance,lastSky,lastT;
extern int q10(int a,int b);
static int offset(int a){ return (256<<8)+128+a; }

bool render_scene(const player_t *p,world_t *w,uint8_t scale,bool refine){
    int x=p->x>>8,zeye=p->z>>8;
    world_follow(w,x,p->y>>8,zeye);
    bool dirty=ceilingDirty;
    if(ceilingDirty)ceiling(w);
    landscape(x,zeye);
    baseX+=(p->x&255)>>2;
    baseZ+=(p->z&255)>>2;
    // Near the ground a short jump succeeds more often. From above,
    // longer clear runs are common. The tests below still require air.
    int newT=((p->y>>8) - (w->bounds[15*PAD+15]&255)>=6)?16384:8192;
    int range=opt_fov_deg<=90?156:MAX_DIR;
    if(newT!=launchT || range!=refreshLimit){
        launchT=newT; refreshLimit=range;
        oldFrac[0]=oldFrac[1]=-2;
    }
    setup_axis(xs,p->x&255,STRIDE_X,FACE_LEFT,0);
    setup_axis(zs,p->z&255,STRIDE_Z,FACE_FRONT,1);
    startCell=w->cells+cell_index(w,x,p->y>>8,zeye);
    if(dirty || oldCell!=startCell){
        prepare_regions(w,p->y>>8);
        oldCell=startCell;
    }
    reconstruct=scale==8;
    zoom=scale;
    int width=320/zoom,height=240/zoom;
    int yaw=p->yaw,pitch=ANG_IDX(p->pitch);
    int sy=sine(yaw),cy=cosine(yaw);
    int sp=sine(pitch),cp=cosine(pitch);
    // Project onto the camera plane. One unit of forward depth is 96.
    int delta=(tangent[opt_fov_deg-60]*2+width/2)/width;
    incX=q10(delta,cy); incZ=-q10(delta,sy);
    limitT=(262144*opt_render_distance)/96;
    // Max projected component at 90 and 120 degrees is bounded by
    // 96*sqrt(1+tan(FOV/2)^2*(1+0.75^2)), including pitch.
    int farCount=opt_fov_deg<=90?5:opt_fov_deg<=107?4:3;
    int forward=cp*24, lift=sp*24;
    int leftX=incX*(width/2),leftZ=incZ*(width/2);
    gfx_Wait();
    uint8_t *screen=(uint8_t*)gfx_vbuffer;
    row_t *r=rows;
    bool reuse=reconstruct && lastPitch==pitch && lastY==p->y &&
        lastDelta==delta && lastT==launchT && lastDistance==opt_render_distance && lastSky==opt_sky;
    if(reconstruct && !reuse)lastPitch=-1;
    for(int j=0;j<height+(reconstruct!=0);j++){
        if((j&3)==0 && sample_keys() && (refine || clear_pending()))return false;
        int dy=height/2-j,z;
        if(reuse){
            z=r->z;
            ray.y=r->y;
            memcpy(levels,r->levels,5);
            maxProbe=r->count;haze=r->haze;layerMask=r->mask;
            afterY=r->after;jumpY=r->jump;rowFloor=r->lowest;
        }else{
            z=forward-q10(dy*delta,sp);
            int y=lift+q10(dy*delta,cp);
            // Y is shared across a row. Compute one descriptor in place to save 8 KiB.
            int yd=(offset(y)>>8)-256;
            ray.y.neg=yd<0;
            ray.y.mag=yd<0?-yd:yd;
            ray.y.frac=p->y&255;
            ray.y.stride=yd<0?-1:1;
            ray.y.face=yd<0?FACE_TOP:FACE_BOTTOM;
            int step=xs[MAX_DIR+ray.y.mag].delta;
            ray.y.delta=step;
            int d=(step>>8)*ray.y.frac+(((step&255)*ray.y.frac+128)>>8);
            ray.y.first=yd==0?0x600000:yd<0?d:step-d;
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
            if(yd<0){
                // Cache the exact lowest Y reached before the distance limit.
                int next=ray.y.first;
                while(next<limitT && floorY>0){floorY--; next+=step;}
            }
            int distance=ray.y.first, jump=0;
            while(distance<launchT){distance+=step;jump++;}
            afterY=distance;
            jumpY=yd<0?-jump:jump;
            static const uint8_t masks[]={63,63,62,60,56,48,32,96,224};
            layerMask=jumpY>=-6 && jumpY<=2?masks[jumpY+6]:255;
            rowFloor=floorY;
            haze=eye<27*32 ? 0 : yd<0 ? (yd<-30 ? 160 : yd<-14 ? 161 : yd<-6 ? 162 : 163) : skyIndex;

            if(reconstruct){
                r->z=z;r->y=ray.y;r->count=maxProbe;
                memcpy(r->levels,levels,5);
                r->haze=haze;r->mask=layerMask;
                r->after=afterY;r->jump=jumpY;r->lowest=rowFloor;
            }
        }
        if(reconstruct)r++;
        // Once the ray leaves the active layers it can only hit a guard.
        tailFloor=rowFloor<w->y0?w->y0:rowFloor;
        if(launchT!=16384 || tailFloor<=editTop)tailFloor=0;
        emptyRow=rowFloor<=minCap ? 0 : rowFloor>maxCap ? 2 : 1;
        int x0=offset(q10(z,sy)), z0=offset(q10(z,cy));
        if(dy==0){
            // Use exactly the same traversal for the crosshair and editing.
            uint8_t oldMask=layerMask,oldRoute=emptyRow;layerMask=255;emptyRow=0;pickCell=NULL; picking=1; rx=x0; rz=z0;
            cast_row(); picking=0;layerMask=oldMask;emptyRow=oldRoute;
            hasBestFace=pickCell && pickT<21846;
            if(hasBestFace){
                int i=pickCell-w->cells;
                selectedBlockX=w->x0+i/STRIDE_X-1;
                selectedBlockZ=w->z0+(i/STRIDE_Z)%PAD-1;
                selectedBlockY=w->y0+i%STRIDE_Z-1;
                selectedFace=pickFace;
            }
        }
        rx=x0-leftX; rz=z0-leftZ;
        if(reconstruct){
            line=lower=samples[j&1]; pixels=41; cast_row();
            if(!j)continue;
            upper=samples[(j&1)^1]; dest=screen;
            resolve();
            screen+=2560;
            continue;
        }
        line=screen; pixels=width; cast_row();
        for(int s=1;s<zoom;s++)memcpy(screen+320*s,screen,320);
        screen+=320*zoom;
    }
    if(reconstruct){
        lastPitch=pitch;lastDelta=delta;lastT=launchT;lastY=p->y;
        lastDistance=opt_render_distance;lastSky=opt_sky;
    }
    gfx_SetColor(1);
    gfx_HorizLine(155,120,11);gfx_VertLine(160,115,11);
    gfx_SetColor(255);
    gfx_HorizLine(156,119,9);gfx_VertLine(159,116,9);
    return true;
}
