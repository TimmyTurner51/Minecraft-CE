#include <graphx.h>
#include <string.h>
#include "render.h"
#include "pigs.h"
#include "blocks.h"
#include "options.h"
#include "texture.h"

const int8_t nox[6]={0,0,-1,1,0,0}, noy[6]={1,-1,0,0,0,0}, noz[6]={0,0,0,0,-1,1};
int selectedBlockX, selectedBlockY, selectedBlockZ, selectedFace;
bool hasBestFace,opaqueBar,backdrop,menuEdges;
uint8_t clipBar, miningTicks, miningStage;
uint8_t *targetCell;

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
horizontal_t *axisNegative;
static int oldFrac[2]={-1,-1},oldLow[2],oldHigh[2];
uint8_t *startCell,*line,*pickCell;
uint8_t pickFace,picking,skyIndex,zoom;
int pickT, pixels, incX, incZ, limitT;
extern int32_t rx,rz; // fourth byte is zero for the assembler's 24-bit load at +1
struct {axis_t x,y,z;} ray;
extern void cast_row(void);
extern void resolve(void);
// The face rasterizer needs six bytes per row after terrain resolution.
uint8_t rasterWork[120*6];
#define samples ((uint8_t (*)[41*8])rasterWork)
uint8_t *upper,*lower,*dest,reconstruct,tallCell;

horizontal_t *axisOrigin;
uint8_t fracByte;
extern void refresh_axis(void);
static void setup_axis(horizontal_t *table,int frac,int stride,int face,int axis,int low,int high){
    // Both signs are refreshed as a pair. A turn at the same camera
    // fraction only needs newly exposed magnitudes.
    if(oldFrac[axis]==frac){
        if(low>=oldLow[axis] && high<=oldHigh[axis])return;
        int a=oldLow[axis],b=oldHigh[axis];
        if(low>=a && low<=b+1){low=b+1;oldHigh[axis]=high;}
        else if(high<=b && high>=a-1){high=a-1;oldLow[axis]=low;}
        else {oldLow[axis]=low;oldHigh[axis]=high;}
    }else {oldLow[axis]=low;oldHigh[axis]=high;}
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
    table[MAX_DIR].frac=fracByte=frac;
    if(low<=high){
        axisOrigin=table+MAX_DIR+low-1;
        axisNegative=table+MAX_DIR-low+1;
        refreshLimit=high;
        refresh_axis();
    }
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
extern void scan_small(void);
static bool smallGrid;
static void prepare_regions(const world_t *w,int y){
    // Use temporary stack space for the two-pass tail maxima.
    // A placed block higher than the row floor disables that rejection.
    memset(regions,255,sizeof regions);
    if(launchT==16384)build_tails();
    int iy=y-w->y0;
    if(iy<6||iy>=LAYERS-2)return;
    if(smallGrid)scan_small();else scan_regions();
}
typedef struct {
    int z,after,jump;
    axis_t y;
    uint8_t levels[5],count,mask,haze,lowest;
} row_t;
static row_t rows[31];
static int lastPitch=-1,lastScale,lastDelta,lastY,lastDistance,lastSky,lastT;
extern int q10(int a,int b);
extern void project_heights(int yd);
int eyeY;
static int offset(int a){ return (256<<8)+128+a; }

// Bound |component| from the four view-plane corners. Q10 rounds
// monotonically, with at most one subpixel of asymmetry about zero.
static void view_axis(int axis,int frac,int forward,int slope,int side,int extent){
    int a=q10(forward,slope);
    if(a<0)a=-a;
    if(side<0)side=-side;
    int radius=side+q10(extent,slope<0?-slope:slope)+3;
    int low=(a-radius+128)>>8,high=(a+radius+128)>>8;
    // A one-entry minimum keeps direction zero a special case.
    if(low<1)low=1;
    if(high<1)high=1;
    if(high>MAX_DIR)high=MAX_DIR;
    setup_axis(axis?zs:xs,frac,axis?STRIDE_Z:STRIDE_X,axis?FACE_FRONT:FACE_LEFT,axis,low,high);
}

bool render_scene(const player_t *p,world_t *w,uint8_t scale,bool refine){
    start_scan();
    int x=p->x>>8,zeye=p->z>>8;
    world_follow(w,x,p->y>>8,zeye);
    bool dirty=ceilingDirty;
    if(ceilingDirty)ceiling(w);
    landscape(x,zeye);
    baseX+=(p->x&255)>>2;
    baseZ+=(p->z&255)>>2;
    // Near the ground a short jump succeeds more often. From above,
    // longer clear runs are common. The tests below still require air.
    int newT=((p->y>>8) - (w->bounds[15*PAD+15]&63)>=6)?16384:8192;
    if(newT!=launchT){
        launchT=newT;
        oldFrac[0]=oldFrac[1]=-2;
    }
    startCell=w->cells+cell_index(w,x,p->y>>8,zeye);
    bool small=newT==8192 && opt_fov_deg<=90;
    if(dirty || oldCell!=startCell || small!=smallGrid){
        smallGrid=small;
        prepare_regions(w,p->y>>8);
        oldCell=startCell;
    }
    // In a live menu only the first 36 lines and two 8-pixel strips
    // are exposed. Interpolate the top just like normal moving terrain.
    bool margin=menuEdges && refine && scale==4;
    if(margin)scale=8;
    reconstruct=scale==8;
    zoom=scale;
    int width=320/zoom,height=240/zoom;
    int yaw=p->yaw,pitch=ANG_IDX(p->pitch);
    int sy=sine(yaw),cy=cosine(yaw);
    int sp=sine(pitch),cp=cosine(pitch);
    // Project onto the camera plane. One unit of forward depth is 96.
    int delta=(tangent[opt_fov_deg-60]*2+width/2)/width;
    bool staging=!backdrop && p==&pc && (scale==4 || (refine && scale==2));
    pigs_view(p,(24576*scale+delta/2)/delta,staging);
    // Keep the crosshair ray and sprite sampling independent of the
    // terrain budget. Only moving, heavily loaded views use 5px stripes.
    if(reconstruct && !margin && (pigVisible>=2 || pigBottom-pigTop>=56 || p->pitch<=-40)){
        zoom=scale=10;
        width=32;height=24;
        delta=(tangent[opt_fov_deg-60]*2+16)/32;
    }
    // Three projected models share the terrain budget. Keep the camera,
    // center ray, 32 horizontal cells and 2x2 mob raster unchanged.
    bool crowded=scale==10 && pigVisible==3 && !menuEdges;
    int layout=crowded?15:scale;
    if(crowded)height=16;
    int rowDelta=crowded?(tangent[opt_fov_deg-60]*3+16)/32:delta;
    pigDepth=NULL;
    incX=q10(delta,cy); incZ=-q10(delta,sy);
    limitT=(262144*opt_render_distance)/96;
    // Max projected component at 90 and 120 degrees is bounded by
    // 96*sqrt(1+tan(FOV/2)^2*(1+0.75^2)), including pitch.
    int farCount=opt_fov_deg<=90?5:opt_fov_deg<=107?4:3;
    eyeY=p->y;
    int eyeCell=eyeY>>8;
    ray.y.frac=eyeY&255;
    int forward=cp*24, lift=sp*24;
    int leftX=incX*(width/2),leftZ=incZ*(width/2);
    int extent=q10(height/2*rowDelta,sp<0?-sp:sp);
    view_axis(0,p->x&255,forward,sy,leftX,extent);
    view_axis(1,p->z&255,forward,cy,leftZ,extent);
    gfx_Wait();
    uint8_t *screen=(uint8_t*)gfx_vbuffer;
    // Pick before the first row so both halves see the same target.
    project_heights((offset(lift)>>8)-256);
    layerMask=255;emptyRow=tailFloor=0;pickCell=NULL;picking=1;
    rx=offset(q10(forward,sy));rz=offset(q10(forward,cy));
    cast_row();picking=0;
    hasBestFace=pickCell && pickT<21846 && *pickCell && *pickCell<=BLOCK_TABLE;
    targetCell=hasBestFace && !backdrop?pickCell:NULL;
    static uint8_t material;
    if(hasBestFace && !backdrop){
        int i=pickCell-w->cells;
        int bx=w->x0+i/STRIDE_X-1,bz=w->z0+(i/STRIDE_Z)%PAD-1,by=w->y0+i%STRIDE_Z-1;
        if(bx!=selectedBlockX || by!=selectedBlockY || bz!=selectedBlockZ || material!=*pickCell)
            miningTicks=miningStage=0;
        selectedBlockX=bx;selectedBlockY=by;selectedBlockZ=bz;
        selectedFace=pickFace;material=*pickCell;
        int width=1+(pickT>12500)+(scale>2 && pickT>16400);
        highlight(material,eyeCell>by?FACE_TOP:FACE_BOTTOM,miningStage,width);
    }else miningTicks=miningStage=0;
    row_t *r=rows;
    bool reuse=reconstruct && lastScale==layout && lastPitch==pitch && lastY==p->y &&
        lastDelta==delta && lastT==launchT && lastDistance==opt_render_distance && lastSky==opt_sky;
    if(reconstruct && !reuse)lastPitch=-1;
    int rowCount=height+(reconstruct && !margin);
    for(int j=0;j<rowCount;j++){
        if((j&3)==0 && j){
            if(poll_scan() && (refine || clear_pending()))return false;
            // Only the native passes leave rasterWork free between rows.
            if(staging && scale==2 && herdNear)pigs_refine();
            if(j+4<rowCount)start_scan();
        }
        int scan=j*layout;
        int z;
        if(reuse){
            z=r->z;
            ray.y=r->y;
            memcpy(levels,r->levels,5);
            maxProbe=r->count;haze=r->haze;layerMask=r->mask;
            afterY=r->after;jumpY=r->jump;rowFloor=r->lowest;
        }else{
            int dy=(height/2-j)*rowDelta;
            z=forward-q10(dy,sp);
            int y=lift+q10(dy,cp);
            // Y is shared across a row. Compute one descriptor in place to save 8 KiB.
            int yd=(offset(y)>>8)-256;
            int shade=(y>>11)+opt_sky-1;
            skyIndex=16+(shade<0?0:shade>11?11:shade);
            project_heights(yd);
            int count=farCount;
            while(count && levels[count-1]>=59)count--;
            maxProbe=eyeCell<27?0:count;

            haze=eyeCell<27 ? 0 : yd<0 ? (yd<-30 ? 160 : yd<-14 ? 161 : yd<-6 ? 162 : 163) : skyIndex;

            if(reconstruct){
                r->z=z;r->y=ray.y;r->count=maxProbe;
                memcpy(r->levels,levels,5);
                r->haze=haze;r->mask=layerMask;
                r->after=afterY;r->jump=jumpY;r->lowest=rowFloor;
            }
        }
        if(reconstruct)r++;
        // Once the ray leaves the active layers it can only hit a guard.
        tailFloor=0;
        if(launchT==16384){
            tailFloor=rowFloor<w->y0?w->y0:rowFloor;
            if(tailFloor<=editTop)tailFloor=0;
        }
        emptyRow=rowFloor<=minCap ? 0 : rowFloor>maxCap ? 2 : 1;
        int x0=offset(q10(z,sy)), z0=offset(q10(z,cy));
        rx=x0-leftX; rz=z0-leftZ;
        // The overlay covers x=8..311 from scanline 36 down. At scale
        // four, just two native rays on either side remain visible.
        bool track=scale==10 ? scan<pigBottom+4 && scan+layout>pigTop && scan<240 :
            !(scan&7) && ((staging && herdNear) || (scan>=pigTop && scan<pigBottom));
        if(track)pigs_start_row(scale);
        else pigDepth=NULL;
        if(margin && j>5){
            // The ray countdown normally puts columns 0 and 39 in
            // hits[41] and hits[2]. Preserve these offsets for depth.
            lower=samples[j&1];
            if(track)pigDepth+=40;
            line=lower;pixels=1;cast_row();
            rx=x0+19*incX;rz=z0+19*incZ;
            if(track)pigDepth-=39;
            line=lower+39*8;pixels=1;cast_row();
            if(track)pigs_depth(scan,8);
        }else if(menuEdges && !margin && j>=9){
            if(track)pigDepth+=78;
            line=screen;pixels=2;cast_row();
            rx=x0+38*incX;rz=z0+38*incZ;
            if(track)pigDepth-=78;
            line=screen+312;pixels=2;cast_row();
            if(track)pigs_depth(scan,4);
            for(int s=1;s<4;s++){
                memcpy(screen+320*s,screen,8);
                memcpy(screen+320*s+312,screen+312,8);
            }
            screen+=1280;
            continue;
        }else if(reconstruct){
            // Only the interior of the opaque 144 x 33 hotbar can
            // be skipped. Keep samples 11 and 28 for interpolation
            // and paired distant probes on either side of the bar.
            line=lower=samples[j&1];
            clipBar=opaqueBar && (scale==10 ? scan>=(crowded?225:220) : (unsigned)(j-27)<3);
            if(clipBar && scale==10){
                // x=90..229 is hidden. Keep a sample on each side for
                // interpolation and align both spans with the full row.
                if(track)pigDepth+=22;
                pixels=11;
                cast_row();
                rx=x0+6*incX;rz=z0+6*incZ;
                if(track)pigDepth-=22;
                line=lower+22*8;
                pixels=11;
            }else if(clipBar && j!=29 && !track){
                // One phantom count preserves the parity for pairing.
                pixels=13;
                // Store the extra ray in slot 12, inside the gap.
                cast_row();
                rx=x0+8*incX;rz=z0+8*incZ;
                line=lower+28*8;
                pixels=13;
            }else pixels=width+1;
            cast_row();
            if(track)pigs_depth(scan,layout);
            if(!j)continue;
            upper=samples[(j&1)^1]; dest=screen;
            if(margin && j==5)clipBar=2; // Half a cell above the panel.
            tallCell=crowded;
            resolve();
            if(!margin || j<5){screen+=320*layout;continue;}
            for(int y=4;y<8;y++){
                memcpy(screen+320*y,screen,8);
                memcpy(screen+320*y+312,screen+312,8);
            }
            screen+=2560;
        }else{
            line=screen; pixels=width; cast_row();
            if(track)pigs_depth(scan,scale);
            for(int s=1;s<zoom;s++)memcpy(screen+320*s,screen,320);
            screen+=320*zoom;
            continue;
        }
        // j == 5 reuses the lower samples of the last blended row.
        for(int y=0;y<8;y++){
            memset(screen,lower[0],8);
            memset(screen+312,lower[39*8],8);
            screen+=320;
        }
    }
    if(reconstruct){
        lastScale=layout;lastPitch=pitch;lastDelta=delta;lastT=launchT;lastY=p->y;
        lastDistance=opt_render_distance;lastSky=opt_sky;
    }
    if(herdNear && !(refine && scale==2))pigs_draw();
    if(backdrop)return true;
    gfx_SetColor(1);
    gfx_HorizLine(155,120,11);gfx_VertLine(160,115,11);
    gfx_SetColor(255);
    gfx_HorizLine(156,119,9);gfx_VertLine(159,116,9);
    return true;
}
