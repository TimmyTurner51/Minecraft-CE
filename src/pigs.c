#include <graphx.h>
#include <sys/timers.h>
#include <string.h>
#include <time.h>
#include "pigs.h"
#include "render.h"
#include "options.h"
#include "pig_skin.h"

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
    const pig_t *animal;
    int side,up,d,fw,rt;
    uint8_t dist;
} model_t;
static model_t models[3];
int pigVisible;
static int f;
static const player_t *cam;
static int sy,cy,sp,cp;
int pigTop,pigBottom;
static void project(void){
    pigVisible=0;pigTop=240;pigBottom=0;
    for(int i=0;i<pigCount;i++){
        if(backdrop && cam!=&pc && i!=0)continue;
        const pig_t *a=pigs+(backdrop && cam!=&pc?1:i);
        int x=a->x-cam->x,z=a->z-cam->z,y=41*256+128-cam->y;
        int ahead=q10(x,sy)+q10(z,cy);
        int d=q10(ahead,cp)+q10(y,sp);
        if(d<168 || d>opt_render_distance*256)continue;
        int side=q10(x,cy)-q10(z,sy),up=q10(y,cp)-q10(ahead,sp);
        // Bound the projected cuboids, including a swinging foot and the muzzle.
        // The lateral and vertical limits widen as the near plane approaches.
        int sx=side*f/d,sy0=-up*f/d;
        int pad=d>320?(f*300+mag(sx)*300)/(d-300)+4:1600;
        int height=d>320?(f*(160+mag(sp)/6)+mag(sy0)*300)/(d-300)+4:1600;
        int t=120+sy0-height,b=120+sy0+height;
        if(mag(sx)>=160+pad || t>=240 || b<=0)continue;
        if(menuEdges && t>=36 && mag(sx)+pad<=152)continue;
        if(!meadow(a->x,a->z))continue;
        if(t<pigTop)pigTop=t>0?t&~7:0;
        if(b>pigBottom)pigBottom=b<240?b:240;
        int k=pigVisible++;
        int distance=(d-96)/24;
        while(k && models[k-1].d<d){models[k]=models[k-1];k--;}
        model_t *s=models+k;
        s->animal=a;s->side=side;s->up=up;s->d=d;s->dist=distance;
        int sn=sine(a->dir*45),cs=cosine(a->dir*45);
        s->fw=q10(-x,sn)+q10(-z,cs);
        s->rt=q10(-x,cs)-q10(-z,sn);
    }
}
void pigs_view(const player_t *p,int focal,bool idle){
    pigVisible=0;pigTop=240;pigBottom=0;
    cam=p;f=focal;
    herdNear=pigCount && mag((p->x>>8)-8)<19 && mag((p->z>>8)-6)<19 &&
        mag((p->y>>8)-41)<16;
    if(!herdNear)return;
    sy=sine(p->yaw);cy=cosine(p->yaw);
    sp=sine(ANG_IDX(p->pitch));cp=cosine(ANG_IDX(p->pitch));
    if(idle){pigTop=0;pigBottom=240;return;}
    project();
}
uint8_t *pigOut,*pigMap,pigDistance;
int pigRowStep;

// Perspective cuboids in camera space. Local axes are forward, up,
// right, measured in sixteenths of a block. Screen Y points down.
typedef struct {int x,y,z;} vec;
typedef struct {uint8_t x,y;} pt;
extern int projectBox(const vec *v,pt *out,int half);
static vec axis[3],origin;
static pt corners[8];
static int viewX,viewY,viewZ;
static vec add(vec a,vec b){
    return (vec){a.x+b.x,a.y+b.y,a.z+b.z};
}
static vec mul(vec a,int n){
    return (vec){a.x*n,a.y*n,a.z*n};
}
static vec point(int x,int y,int z){
    return add(origin,add(mul(axis[0],x),add(mul(axis[1],y),mul(axis[2],z))));
}
extern void quad(const pt *a,const pt *b,const pt *c,const pt *d,const uint8_t *tile);
#define face(a,b,c,d,tile) quad(corners+a,corners+b,corners+c,corners+d,skin[tile])
// Front, rear, flank, top, bottom. Local orientation is fixed across turns.
enum {TORSO,HEAD,NOSE,LEG};
static const uint8_t maps[][5]={
    {CHEST,RUMP,FLANK,BACK,BELLY},
    {FACE,CHEST,CHEEK,BACK,BELLY},
    {SNOUT,LIP,LIP,CHEST,LIP},
    {HOOF,HOOF,HOOF,FLANK,BELLY}
};
static void box(vec base,vec dx,vec dy,vec dz,int sx,int sy,int sz,int part){
    vec v[8];
    v[0]=base;
    v[1]=add(base,dx);
    v[2]=add(base,dy);
    v[3]=add(v[1],dy);
    for(int i=0;i<4;i++)v[i+4]=add(v[i],dz);
    if(!projectBox(v,corners,f>>1))return;
    const uint8_t *m=maps[part];
    if(sx>0)face(3,7,5,1,m[0]);
    if(sx<0 && part!=NOSE)face(6,2,0,4,m[1]);
    if(sz>0)face(7,6,4,5,m[2]);
    if(sz<0)face(3,2,0,1,m[2]);
    if(sy>0)face(3,7,6,2,m[3]);
    if(sy<0)face(0,4,5,1,m[4]);
}
static int which(int a,int lo,int hi){
    return a>hi?1:a<lo?-1:0;
}
static void body(void){
    box(point(-8,6,-5),mul(axis[0],16),mul(axis[1],8),mul(axis[2],10),
        which(viewX,-128,128),which(viewY,96,224),which(viewZ,-80,80),TORSO);
}
static void nose(void){
    box(point(14,9,-2),mul(axis[0],2),mul(axis[1],3),mul(axis[2],4),
        which(viewX,224,256),which(viewY,144,192),which(viewZ,-32,32),NOSE);
}
static void head(void){
    // Facing away, the head hides the muzzle unless the cheek or top
    // is sufficiently foreshortened to see around its edge.
    if(viewX<=224 && (mag(viewZ)>288-viewX || viewY>640-viewX*2 || viewY<viewX-96))nose();
    box(point(6,8,-4),mul(axis[0],8),mul(axis[1],8),mul(axis[2],8),
        which(viewX,96,224),which(viewY,128,256),which(viewZ,-64,64),HEAD);
    if(viewX>224)nose();
}
static void solid(const model_t *s){
    const pig_t *p=s->animal;
    int yaw=ANG_IDX(p->dir*45-cam->yaw);
    int si=sine(yaw),co=cosine(yaw);
    axis[0]=(vec){q10(16,si),q10(q10(16,co),sp),q10(q10(16,co),cp)};
    axis[1]=(vec){0,-q10(16,cp),q10(16,sp)};
    axis[2]=(vec){q10(16,co),-q10(q10(16,si),sp),-q10(q10(16,si),cp)};
    origin=(vec){s->side,-s->up,s->d};
    origin=add(origin,mul(axis[1],-8));
    viewX=s->fw;viewY=cam->y-41*256;viewZ=s->rt;
    int stride=p->rest?0:((p->phase<128?p->phase:255-p->phase)-64)/21;
    int x0=viewX<0?5:-5,z0=viewZ<0?3:-3;
    // The upper faces of all four legs are internal to the torso.
    vec footX=mul(axis[0],4),footZ=mul(axis[2],4),shin=mul(axis[1],6);
    vec delta=mul(axis[0],stride);
    vec tilted[2]={add(shin,delta),add(shin,mul(delta,-1))};
    for(int i=0;i<4;i++){
        int x=i&2?-x0:x0,z=i&1?-z0:z0;
        bool pair=(x<0)==(z<0);
        int swing=pair?stride:-stride;
        // Pivot at the hip. The two diagonally opposite legs move together.
        vec foot=point(x+swing-2,0,z-2);
        box(foot,footX,tilted[pair],footZ,
            which(viewX,x*16-32,x*16+32),viewY<0?-1:0,which(viewZ,z*16-32,z*16+32),LEG);
    }
    if(menuEdges)sample_keys();
    if(viewX<112){head();body();}
    else{body();head();}
}

static void draw_models(void){
    pigMap=depth[0];
    for(int i=0;i<pigVisible;i++){
        if(i)sample_keys();
        pigDistance=models[i].dist;
        solid(models+i);
    }
}
void pigs_draw(void){
    pigOut=(uint8_t*)gfx_vbuffer;
    pigRowStep=319;
    draw_models();
}

// At rest the 160 by 120 terrain has two identical lines per row.
// Keep the even line clean, composite on its odd partner, then publish
// the completed pair to the display. Leave HUD pixels on screen intact.
static int oldTop,oldBottom;
static void publish(uint8_t *out,const uint8_t *in,int start,int n){
    if(!n)return;
    memcpy(out+start,in+start,n);
    memcpy(out+320+start,in+start,n);
}
static void animate(void){
    project();
    uint8_t *page=(uint8_t*)gfx_vbuffer;
    uint8_t *display=page==gfx_vram?gfx_vram+76800:gfx_vram;
    int t=pigTop<oldTop?pigTop:oldTop;
    int b=pigBottom>oldBottom?pigBottom:oldBottom;
    oldTop=pigTop;oldBottom=pigBottom;
    if(t>=b)return;
    for(int y=t;y<b;y+=2)memcpy(page+320*y+320,page+320*y,320);
    pigOut=page+320;
    pigRowStep=-1; // The two stores land on the same scanline.
    draw_models();
    for(int y=t;y<b;y+=2){
        if(!(y&15))sample_keys();
        uint8_t *out=display+320*y,*in=page+320*y+320;
        int left=320,right=320;
        if(y>=206){left=88;right=232;}
        else if(y>=114 && y<=124){left=154;right=166;}
        else if(y>=190 && y<204 && !in[-320+113]){left=113;right=207;}
        else if(y<52 && !in[-320+4]){left=4;right=304;}
        else if(y>=20 && y<34 && flying){left=265;right=304;}
        publish(out,in,0,left);
        publish(out,in,right,320-right);
    }
}
void pigs_idle(void){
    oldTop=240;oldBottom=0;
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
