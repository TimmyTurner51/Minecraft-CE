#include <graphx.h>
#include <sys/timers.h>
#include <string.h>
#include <time.h>
#include "pigs.h"
#include "render.h"
#include "options.h"
#include "pig_art.h"

#ifndef PIG_COUNT
#define PIG_COUNT 3
#endif
uint8_t pigCount=PIG_COUNT;
bool herdNear;
typedef struct {int x,z; uint8_t dir,phase,timer,rest;} pig_t;
static const pig_t start[]={
    {1536,1408,2,0,51,0}, {2240,2020,4,34,38,0}, {2936,1744,5,61,25,0}
};
pig_t pigs[3];
static const int8_t dx[]={0,5,7,5,0,-5,-7,-5};
static unsigned randomState;
static uint8_t random_byte(void){
    randomState=randomState*13751u+17331u;
    return randomState>>16;
}
_Static_assert(PIG_COUNT>=0 && PIG_COUNT<=3,"Up to three pigs");
void pigs_reset(void){
    memcpy(pigs,start,sizeof pigs);
    randomState=worldSeed+97;
}
void pigs_init(void){
    static const uint16_t colors[]={
        gfx_RGBTo1555(159,66,73),gfx_RGBTo1555(228,117,113),
        gfx_RGBTo1555(255,150,140),gfx_RGBTo1555(255,189,166),
        gfx_RGBTo1555(76,39,50),gfx_RGBTo1555(119,65,65),
        gfx_RGBTo1555(197,77,89),gfx_RGBTo1555(252,187,145),
        gfx_RGBTo1555(255,227,185),gfx_RGBTo1555(255,128,132)
    };
    for(int i=0;i<10;i++)gfx_palette[i<4?28+i:243+i]=colors[i];
    pigs_reset();
}

// A small home herd on the flat cabin meadow. Test the swept footprint
// against the active voxel cache, including holes and player edits.
static bool meadow(int x,int z){
    if(x<1152 || x>3056 || z<796 || z>2112)return false;
    int l=(x-99)>>8,r=(x+99)>>8,t=(z-99)>>8,b=(z+99)>>8;
    if(l<world.x0 || r>=world.x0+SIDE || t<world.z0 || b>=world.z0+SIDE ||
       world.y0>40 || world.y0+LAYERS<=41)return false;
    const uint8_t *p=world.cells+cell_index(&world,l,40,t);
    if(!p[0] || p[1])return false;
    if(t!=b && (!p[STRIDE_Z] || p[STRIDE_Z+1]))return false;
    if(l!=r){
        p+=STRIDE_X;
        if(!p[0] || p[1])return false;
        if(t!=b && (!p[STRIDE_Z] || p[STRIDE_Z+1]))return false;
    }
    return true;
}
static int mag(int x){return x<0?-x:x;}
void pigs_step(int ticks){
    if(!pigCount || !ticks || !world.ready)return;
    for(int i=0;i<pigCount;i++){
        pig_t *a=pigs+i;
        if(mag((pc.x>>8)-(a->x>>8))>12 || mag((pc.z>>8)-(a->z>>8))>12 ||
            mag((pc.y>>8)-41)>8)continue;
        if(a->timer<=ticks){
            uint8_t r=random_byte();
            a->rest=!a->rest && !(r&3);
            if(!a->rest)a->dir=(a->dir+1+(r>>5))&7;
            a->timer=a->rest?12+(r&15):24+(r&63);
        }else a->timer-=ticks;
        if(a->rest)continue;
        int x=a->x+dx[a->dir]*ticks,z=a->z+dx[(a->dir+2)&7]*ticks;
        bool ok=meadow(x,z);
        for(int j=0;ok && j<pigCount;j++)
            if(i!=j && mag(x-pigs[j].x)<268 && mag(z-pigs[j].z)<268)ok=false;
        if(ok){
            a->x=x;a->z=z;
            a->phase+=ticks*12;
        }else{
            a->dir=(a->dir+3+(random_byte()%3))&7;
            a->timer=25;
        }
    }
}

// Save one terrain depth per 8x8 tile. The DDA runs right-to-left in
// its pixel countdown, so this row is indexed in reverse order.
static uint8_t depth[30][40],hits[162];
uint8_t *pigDepth;
void pigs_depth(int y,int scale){
    // Each group of four 10-pixel samples spans five depth tiles.
    // Assign tiles by their centre. The third sample covers two rows.
    if(scale==10){
        int first=(y+3)>>3;
        uint8_t *out=depth[first],*p=hits+33;
        for(int i=0;i<8;i++){
            *out++=*p--;*out++=*p--;
            *out++=*p;*out++=*p--;*out++=*p--;
        }
        if((y%40)==20)memcpy(depth[first+1],depth[first],40);
        return;
    }
    int stride=8/scale;
    uint8_t *out=depth[y>>3],*p=hits+1+40*stride;
    for(int i=0;i<40;i++){
        out[i]=*p;
        p-=stride;
    }
}
void pigs_start_row(int scale){
    memset(hits,255,scale>=8?42:sizeof hits);
    pigDepth=hits+1-(scale>=8);
}
extern int q10(int a,int b);
typedef struct {
    int l,r,t,b,step,u,v;
    uint8_t dist;
    const uint16_t *art;
    int legs;
} sprite_t;
static sprite_t sprites[3];
int pigVisible;
static int f;
static const player_t *cam;
static int sy,cy,sp,cp;
int pigTop,pigBottom;
static void project(void);
void pigs_view(const player_t *p,int focal,bool idle){
    pigVisible=0;
    pigTop=240;pigBottom=0;
    cam=p;f=focal;
    herdNear=pigCount && mag((p->x>>8)-8)<19 && mag((p->z>>8)-6)<19 &&
        mag((p->y>>8)-41)<16;
    if(!herdNear)return;
    sy=sine(p->yaw);cy=cosine(p->yaw);
    sp=sine(ANG_IDX(p->pitch));cp=cosine(ANG_IDX(p->pitch));
    if(idle){pigTop=0;pigBottom=240;return;}
    project();
    for(int i=0;i<pigVisible;i++){
        if(sprites[i].t<pigTop)pigTop=sprites[i].t&~7;
        if(sprites[i].b>pigBottom)pigBottom=sprites[i].b;
    }
}
static void project(void){
    pigVisible=0;
    for(int i=0;i<pigCount;i++){
        // One preview pig beside the title buttons.
        if(backdrop && cam!=&pc && i!=0)continue;
        pig_t *a=pigs+(backdrop && cam!=&pc?1:i);
        int x=a->x-cam->x,z=a->z-cam->z,y=41*256+128-cam->y;
        int ahead=q10(x,sy)+q10(z,cy);
        int d=q10(ahead,cp)+q10(y,sp);
        if(d<168 || d>opt_render_distance*256)continue;
        int side=q10(x,cy)-q10(z,sy),up=q10(y,cp)-q10(ahead,sp);
        int size=(f*4096+d/2)/d;
        if(size>2048)size=2048;
        int cx=160+(side*f)/d,mid=120-(up*f)/d;
        // Quantize the bearing relative to the viewer, including off-axis
        // views. Mirror the right-hand poses for the other three directions.
        int fw=q10(-x,sine(a->dir*45))+q10(-z,cosine(a->dir*45));
        int rt=q10(-x,cosine(a->dir*45))-q10(-z,sine(a->dir*45));
        int angle=mag(rt)*5<mag(fw)*2?0:mag(fw)*5<mag(rt)*2?2:1;
        if(fw<0)angle=4-angle;
        bool flip=rt<0;
        int l=cx-((size*(flip?16:12)+128)>>8);
        int t=mid-((12*size+128)>>8);
        int r=l+((28*size+128)>>8),b=t+((24*size+128)>>8);
        // Trim clear margins across all three poses with one texel
        // of slack for rounding in the fixed-point sampler.
        static const uint8_t left[]={6,1,1,1,6},right[]={9,1,0,1,9},top[]={3,3,1,0,0};
        int x0=l+((size*(flip?right[angle]:left[angle]))>>8);
        int y0=t+((size*top[angle])>>8);
        r-=(size*(flip?left[angle]:right[angle]))>>8;
        if(x0>=320 || r<=0 || y0>=240 || b<=0)continue;
        if(menuEdges && t>=36 && l>=8 && r<=312)continue;
        if(!meadow(a->x,a->z))continue;
        int k=pigVisible++;
        int distance=(d-96)/24;
        while(k && sprites[k-1].dist<distance){sprites[k]=sprites[k-1];k--;}
        sprite_t *s=sprites+k;
        int step=65536/size;
        s->l=x0<0?0:x0;s->r=r>320?320:r;
        s->t=y0<0?0:y0;s->b=b>240?240:b;
        int u=(s->l-l)*step+step/2;
        s->u=flip?28*256-1-u:u;
        s->step=flip?-step:step;
        s->v=(s->t-t)*step+step/2;
        s->dist=distance;s->art=poses[angle];
        s->legs=a->rest?0:(a->phase&64)?(a->phase&128?22:11):0;
    }
}

// The short inner loop samples one Q8 source coordinate per LCD pixel.
extern void pig_span(void);
uint8_t *pigOut,*pigMap,pigDistance;
const uint8_t *pigTex;
int pigU,pigDU,pigX,pigN;
extern void pig_pairs(void);
// Clip before scaling. The maximum projected width is 224, so the
// eight-bit assembly loop never wraps and no pair crosses a panel edge.
static void pairs(const sprite_t *s,int l,int t,int r,int b){
    if(r-l<2 || t>=b)return;
    pigN=(r-l)>>1;
    pigDistance=s->dist;
    pigU=s->u+(l-s->l)*s->step;
    pigDU=s->step*2;
    pigX=l;
    t&=~1;
    int du=mag(pigDU),v=s->v+((t-(s->t&~1))>>1)*du;
    pigOut=(uint8_t*)gfx_vbuffer+320*t+l;
    for(int y=t;y<b;y+=2){
        if((y&15)==0)sample_keys();
        int row=v>>8;
        if(row>=24)break;
        pigMap=depth[y>>3];
        pigTex=atlas+s->art[row+(row>=13?s->legs:0)];
        if(pigTex!=atlas)pig_pairs();
        v+=du;
        if(y+2<b)pigOut+=640;
    }
}

typedef struct {int l,t,r,b;} bounds_t;
static bounds_t last;
static uint8_t scratch[320];
static int min2(int a,int b){return a<b?a:b;}
static int max2(int a,int b){return a>b?a:b;}

void pigs_draw(void){
    for(int i=0;i<pigVisible;i++){
        const sprite_t *s=sprites+i;
        if(!menuEdges){
            pairs(s,s->l,s->t,s->r,s->b);
        }else{
            pairs(s,s->l,s->t,s->r,min2(36,s->b));
            int t=max2(36,s->t);
            pairs(s,s->l,t,min2(8,s->r),s->b);
            pairs(s,max2(312,s->l),t,s->r,s->b);
        }
    }
}

// At rest keep the sharp terrain untouched on the hidden LCD page.
// Composite only the area covered by this frame or the previous one.
static void animate(void){
    project();
    bounds_t area={320,240,0,0};
    for(int i=0;i<pigVisible;i++){
        sprite_t *s=sprites+i;
        area.l=min2(area.l,s->l);area.r=max2(area.r,s->r);
        area.t=min2(area.t,s->t);area.b=max2(area.b,s->b);
    }
    uint8_t *page=(uint8_t*)gfx_vbuffer;
    uint8_t *display=page==gfx_vram?gfx_vram+76800:gfx_vram;
    bounds_t now=area;
    area.l=min2(area.l,last.l);area.r=max2(area.r,last.r);
    area.t=min2(area.t,last.t);area.b=max2(area.b,last.b);
    last=now;
    int w=area.r-area.l;
    for(int y=area.t;y<area.b;y++){
        if((y&15)==0)sample_keys();
        uint8_t *clean=page+320*y,*out=scratch;
        memcpy(out+area.l,clean+area.l,w);
        pigMap=depth[y>>3];
        for(int i=0;i<pigVisible;i++){
            sprite_t *s=sprites+i;
            if(y<s->t || y>=s->b)continue;
            int v=s->v>>8;
            s->v+=mag(s->step);
            if(v>=24)continue;
            pigTex=atlas+s->art[v+(v>=13?s->legs:0)];
            pigOut=out+s->l;
            pigX=s->l;pigN=s->r-s->l;
            pigU=s->u;pigDU=s->step;pigDistance=s->dist;
            pig_span();
        }
        // Preserve the hotbar, crosshair and opaque HUD badges.
        if(y>=207)memcpy(out+88,clean+88,144);
        if(y>=115 && y<=125)memcpy(out+155,clean+155,11);
        if(y<52 && !clean[4])memcpy(out,clean,320);
        if(y>=21 && y<34 && flying)memcpy(out+265,clean+265,39);
        if(y>=190 && y<204 && !clean[113])memcpy(out+113,clean+113,94);
        memcpy(display+320*y+area.l,out+area.l,w);
    }
}
void pigs_idle(void){
    last=(bounds_t){320,240,0,0};
    gfx_BlitBuffer();
    uint32_t then=clock();
    animate();
    while(!sample_keys()){
        uint32_t now=clock();
        if(now-then<3072){delay(4);continue;}
        then+=3072;
        pigs_step(3);
        animate();
    }
}
