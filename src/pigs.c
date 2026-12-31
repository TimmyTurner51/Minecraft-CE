#include <graphx.h>
#include <sys/timers.h>
#include <string.h>
#include <time.h>
#include "pigs.h"
#include "render.h"
#include "options.h"
#include "pig_skin.h"
#include "blocks.h"

#ifndef PIG_COUNT
#define PIG_COUNT 3
#endif
uint8_t pigCount=PIG_COUNT;
bool herdNear;
enum {PIG,SHEEP,ZOMBIE,SPIDER,COW,HEN};
static bool enemy(int type){return type==ZOMBIE || type==SPIDER;}
typedef struct {int x,z; uint8_t dir,phase,timer,rest,y,type,hp;} pig_t;
static const pig_t start[]={
    {1536,1408,2,0,51,0,41,PIG,1}, {2240,2020,4,34,38,0,41,PIG,1},
    {2936,1744,5,61,25,0,41,PIG,1}
};
pig_t pigs[3];
uint8_t hearts;
unsigned sunTime;
// One revolution is 120 seconds of the CE's 32768 Hz clock. The
// eight-tick physics clamp must never discard time from the sun.
static uint32_t sunClock;
void sun_resume(void){sunClock=clock();}
bool night;
static uint8_t immunity,recovery;
static uint16_t daylight[231];
static int oldLight;
static void light(int level){
    if(level==oldLight)return;
    oldLight=level;
    // Palette changes shade both pages in place, including stationary views.
    // Keep interface colours and emissive accents independent of daylight.
    for(int i=16;i<=246;i++){
        if(i>=152 && i<160)continue;
        unsigned c=daylight[i-16];
        if(level==16){gfx_palette[i]=c;continue;}
        int r=(c>>10&31)*level/16;
        int g=(c>>5&31)*(level+1)/17;
        int b=(c&31)*(level+6)/22;
        if(i<28){r=r*level/16;g=g*level/16;b=b*(level+4)/20;}
        gfx_palette[i]=(r<<10)|(g<<5)|b;
    }
}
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
    sun_resume();
    sunTime=0;hearts=5;immunity=recovery=0;night=false;
    light(16);
#ifndef CAPTURE
    // The fixed poses are reserved for the title and repeatable captures.
    if(!backdrop)memset(pigs,0,sizeof pigs);
#endif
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
    static const uint16_t accents[]={
        gfx_RGBTo1555(251,65,62),gfx_RGBTo1555(103,39,47),
        gfx_RGBTo1555(190,249,86),gfx_RGBTo1555(35,25,48),
        gfx_RGBTo1555(255,140,48),gfx_RGBTo1555(252,209,89),
        gfx_RGBTo1555(201,189,161),gfx_RGBTo1555(238,232,212)
    };
    for(int i=0;i<8;i++)gfx_palette[152+i]=accents[i];
    for(int i=16;i<=246;i++)daylight[i-16]=gfx_palette[i];
    pigs_reset();
}

static int mag(int x){return x<0?-x:x;}
static bool local(const pig_t *a,const player_t *p){
    return a->y && mag((p->x>>8)-(a->x>>8))<=13 &&
        mag((p->z>>8)-(a->z>>8))<=13 && mag((p->y>>8)-a->y)<=10;
}
// Require room for the whole footprint, with one-block steps and no
// teleporting through cliffs. Column bounds supply the natural spawn Y.
static int footing(int x,int z,int y){
    if(x<=-8388480 || x>=8388480 || z<=-8388480 || z>=8388480)return 0;
    int l=(x-90)>>8,r=(x+90)>>8,t=(z-90)>>8,b=(z+90)>>8;
    if(l<world.x0 || r>=world.x0+SIDE || t<world.z0 || b>=world.z0+SIDE ||
       y<world.y0+2 || y+2>=world.y0+LAYERS)return 0;
    int highest=y-1;
    bool roof=false;
    for(int i=l;i<=r;i++)for(int j=t;j<=b;j++){
        const uint8_t *v=world.cells+cell_index(&world,i,y,j);
        if(v[1] || (v[0] && v[2]) || (!v[0] && !v[-1] && !v[-2]))return 0;
        roof|=v[2]!=0;
        int h=y+(v[0]!=0)-(!v[0] && !v[-1]);
        if(h>highest)highest=h;
    }
    return roof && highest>y?0:highest;
}
static bool free_of_others(int x,int z,const pig_t *a){
    for(const pig_t *p=pigs;p<pigs+pigCount;p++)
        if(p!=a && p->y && mag(x-p->x)<240 && mag(z-p->z)<240)return false;
    return true;
}
extern int q10(int a,int b);
static void spawn(pig_t *a,int slot){
    // Vary the herd by seed and 16-block pasture, keeping the same three slots.
    int pasture=(worldSeed^(pc.x>>12)^(pc.z>>12))&1;
    int type=night && slot<2 ? ZOMBIE+slot :
        slot==0?(pasture?COW:PIG):slot==1?SHEEP:(pasture?HEN:COW);
    if(slot==2)random_byte(); // Keep the seeded bearing sequence stable.
    // First try a patch in front. Retry on another bearing if obstructed.
    for(int tries=0;tries<4;tries++){
        int spread=enemy(type)?slot*24-18:slot*25-28;
        int angle=ANG_IDX(pc.yaw+(tries?random_byte()+52:spread+random_byte()%14));
        int radius=4+(random_byte()&3);
        int x=(pc.x>>8)+q10(radius,sine(angle)),z=(pc.z>>8)+q10(radius,cosine(angle));
        if(x<=-32768 || x>=32767 || z<=-32768 || z>=32767 ||
           (unsigned)(x-world.x0)>=SIDE || (unsigned)(z-world.z0)>=SIDE)continue;
        int y=1+(world.bounds[(x-world.x0+1)*PAD+z-world.z0+1]&63);
        uint8_t floor=world_read(&world,x,y-1,z);
        if(floor!=BLOCK_GRASS && floor!=BLOCK_DIRT && floor!=BLOCK_STONE)continue;
        x=x*256+128;z=z*256+128;
        if(footing(x,z,y)!=y || !free_of_others(x,z,a))continue;
        *a=(pig_t){x,z,(random_byte()&7),random_byte(),enemy(type)?0:24+(random_byte()&31),0,
                   y,type,type==ZOMBIE?3:2};
        return;
    }
    a->timer=8;
}
static void time_of_day(unsigned t){
    sunTime=t<3840?t:t%3840;
    int shade=sunTime<1664?0:sunTime<1920?(sunTime-1664)>>4:
        sunTime<3584?16:(3840-sunTime)>>4;
    light(16-(shade*8+8)/16);
    bool dark=sunTime>=1920 && sunTime<3584;
    if(dark!=night){
        night=dark;
        memset(pigs,0,2*sizeof(pig_t));
    }
}
static void sun_step(void){
    uint32_t now=clock();
    uint32_t elapsed=now-sunClock;
    if(elapsed<1024)return;
    sunClock=now-(elapsed&1023);
    time_of_day(sunTime+(elapsed>>10));
}
void skip_time(void){
    sun_resume();
    time_of_day(night?0:1920);
}
void populate(void){
    if(!world.ready)return;
    for(int i=0;i<pigCount;i++)
        if(!local(pigs+i,&pc) && (pigs[i].y || !pigs[i].timer)){
            pigs[i].y=0;
            spawn(pigs+i,i);
        }
}
static int bearing(int x,int z){
    int u=mag(x),v=mag(z);
    if(2*u<v)return z<0?4:0;
    if(2*v<u)return x<0?6:2;
    return x<0?(z<0?5:7):(z<0?3:1);
}
// Enemy contact still requires clear space at the player and mob heights.
static bool reach(const pig_t *a,int x,int z){
    if(mag(pc.y-a->y*256-410)>230)return false;
    for(int i=1;i<=6;i++){
        int u=(pc.x-((x*i)/7))>>8,v=(pc.z-((z*i)/7))>>8;
        if(world_read(&world,u,a->y,v) || world_read(&world,u,a->y+1,v))return false;
    }
    return true;
}
enum { HURT=2 };
static pig_t *aimed_mob(void);
void strike(int ticks){
    if(recovery || !pigCount || !world.ready || menuEdges || backdrop)return;
    pig_t *target=aimed_mob();
    if(target){
        // The pending simulation step covers time before this swing.
        recovery=9+ticks;
        target->hp--;
        target->rest=HURT;
        target->timer=6+ticks;
    }
}
void pigs_step(int ticks){
    if(!world.ready)return;
    sun_step();
    if(!ticks)return;
    immunity=immunity>ticks?immunity-ticks:0;
    recovery=recovery>ticks?recovery-ticks:0;
    for(int i=0;i<pigCount;i++){
        pig_t *a=pigs+i;
        if(!local(a,&pc)){
            if(a->y){a->y=0;a->timer=0;}
            if(a->timer>ticks){a->timer-=ticks;continue;}
            spawn(a,i);
            if(!a->y)continue;
        }
        int px=pc.x-a->x,pz=pc.z-a->z;
        bool hostile=enemy(a->type);
        if(a->rest==HURT){
            // Show the final hit too. A defeated mob cannot deal damage.
            if(a->timer>ticks){a->timer-=ticks;continue;}
            a->rest=0;
            if(!a->hp){a->y=0;a->timer=160;continue;}
            a->dir=hostile?bearing(px,pz):bearing(-px,-pz);
            a->timer=hostile?6:32;
            continue;
        }
        if(hostile){
            if(a->timer<=ticks){a->rest=0;a->dir=bearing(px,pz);a->timer=6;}
            else a->timer-=ticks;
            if(a->rest)continue;
            if(mag(px)<336 && mag(pz)<336 && reach(a,px,pz)){
                if(!immunity && !flying && !backdrop && hearts){
                    hearts--;immunity=48;
                }
                continue;
            }
        }else if(mag(px)<384 && mag(pz)<384 && mag(pc.y-a->y*256)<640){
            // Turn away before walking into the player. Keep the escape
            // heading for a short time after leaving the player's reach.
            a->dir=bearing(-px,-pz);a->timer=16;a->rest=0;
        }else if(a->timer<=ticks){
            uint8_t r=random_byte();
            a->rest=!a->rest && !(r&3);
            if(!a->rest)a->dir=(a->dir+1+(r>>5))&7;
            a->timer=a->rest?12+(r&15):24+(r&63);
        }else a->timer-=ticks;
        if(a->rest)continue;
        int pace=ticks*(a->type==SPIDER?3:hostile?2:1);
        int x=a->x+dx[a->dir]*pace,z=a->z+dx[(a->dir+2)&7]*pace;
        int y=footing(x,z,a->y);
        if(y && free_of_others(x,z,a)){
            a->x=x;a->z=z;a->y=y;a->phase+=ticks*12;
        }else{
            a->dir=(a->dir+(hostile?(random_byte()&1?2:6):3+random_byte()%3))&7;
            a->timer=hostile?9:25;
            int ground=footing(a->x,a->z,a->y);
            if(!ground){a->y=0;a->timer=8;}else a->y=ground;
        }
    }
}
// An opaque lower-left ribbon remains readable in either palette.
static void status(uint8_t *page){
    static const uint8_t heart[][10]={
        {0,152,152,152,0,0,152,152,152,0},
        {152,5,152,152,152,152,152,152,152,152},
        {152,152,152,152,152,152,152,152,152,152},
        {0,0,152,152,152,152,152,152,0,0},
        {0,0,0,0,152,152,0,0,0,0}
    };
    static const uint8_t sun[]={4,14,31,14,4};
    static const uint8_t moon[]={14,24,24,28,14};
    for(int y=0;y<18;y+=2){
        uint8_t *p=page+320*(216+y)+6;
        memset(p,0,76);
        if(y>=4 && y<14){
            int row=(y-4)>>1;
            int mask=night?moon[row]:sun[row];
            for(int x=0;x<5;x++)if(mask&(16>>x))
                p[3+x*2]=p[4+x*2]=night?5:157;
            uint8_t *h=p+15;
            for(int i=0;i<hearts;i++,h+=12)memcpy(h,heart[row],10);
            for(int i=hearts;i<5;i++,h+=12)
                for(int j=0;j<10;j++)if(heart[row][j])h[j]=153;
        }
        memcpy(p+320,p,76);
    }
    // Gold and blue half-days, with one marker pixel per two seconds.
    uint8_t *bar=page+320*232+14;
    memset(bar,121,30);memset(bar+30,3,30);
    bar[sunTime>>6]=night?5:157;
    memcpy(bar+320,bar,60);
}
void mob_hud(void){status((uint8_t*)gfx_vbuffer);}

// Save one terrain depth per 8x8 tile. The DDA runs right-to-left in
// its pixel countdown, so this row is indexed in reverse order.
static uint8_t depth[30][40],hits[162];
uint8_t *pigDepth;
void pigs_depth(int y,int scale){
    // Each group of four 10-pixel samples spans five depth tiles.
    // Assign tiles by their centre. The third sample covers two rows.
    if(scale>=10){
        int first=(y+3)>>3;
        uint8_t *out=depth[first],*p=hits+33;
        for(int i=0;i<8;i++){
            *out++=*p--;*out++=*p--;
            *out++=*p;*out++=*p--;*out++=*p--;
        }
        if(((y+scale+3)>>3)>first+1)memcpy(depth[first+1],depth[first],40);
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
        if(!local(a,cam))continue;
        int x=a->x-cam->x,z=a->z-cam->z,y=a->y*256+128-cam->y;
        int ahead=q10(x,sy)+q10(z,cy);
        int d=q10(ahead,cp)+q10(y,sp);
        if(d<168 || d>opt_render_distance*256)continue;
        int side=q10(x,cy)-q10(z,sy),up=q10(y,cp)-q10(ahead,sp);
        // Bound the projected cuboids, including a swinging foot and the muzzle.
        // The lateral and vertical limits widen as the near plane approaches.
        int sx=side*f/d,sy0=-up*f/d;
        int pad=d>320?(f*300+mag(sx)*300)/(d-300)+4:1600;
        int height=d>320?(f*(160+mag(sp)/6)+mag(sy0)*300)/(d-300)+4:1600;
        if(a->type==ZOMBIE)height+=d>320?(f*256+mag(sy0)*256)/(d-300):240;
        int t=120+sy0-height,b=120+sy0+height;
        if(mag(sx)>=160+pad || t>=240 || b<=0)continue;
        if(menuEdges && t>=36 && mag(sx)+pad<=152)continue;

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
    herdNear=pigCount!=0;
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
vec mobAxes[3],mobOrigin;
#define axis mobAxes
#define origin mobOrigin
extern void partVerts(vec *out,int x,int y,int z,int w,int h,int d);
extern void boxVerts(vec *out,vec origin,vec w,vec h,vec d);
static pt corners[8];
static int viewX,viewY,viewZ;
static vec add(vec a,vec b){
    return (vec){a.x+b.x,a.y+b.y,a.z+b.z};
}
static vec mul(vec a,int n){
    return (vec){a.x*n,a.y*n,a.z*n};
}
static inline __attribute__((always_inline)) vec point(int x,int y,int z){
    return add(origin,add(mul(axis[0],x),add(mul(axis[1],y),mul(axis[2],z))));
}
extern void quad(const pt *a,const pt *b,const pt *c,const pt *d,const uint8_t *tile);
#include "pasture.h"
// Tint one face at a time. The terrain row beyond the projected
// vertices is free while models draw. Keep the scene palette intact.
#define redFace (hits+72)
static bool flashing;
static const uint8_t *tint(const uint8_t *tile){
    for(int i=0;i<64;i++){
        unsigned c=gfx_palette[tile[i]];
        unsigned lightness=((c>>10)&31)+((c>>5)&31)+(c&31);
        redFace[i]=lightness<13?153:lightness>68?29:152;
    }
    return redFace;
}
#define face(a,b,c,d,tile) quad(corners+a,corners+b,corners+c,corners+d,flashing?tint(art[tile]):art[tile])
// Front, rear, flank, top, bottom. Local orientation is fixed across turns.
enum {TORSO,HEAD,NOSE,LEG,FLEECE,RAM,SOCKS,UNDEAD,JACKET,ARMS,TROUSER,ABDOMEN,MANDIBLE,CLAW,
      HIDE,MUZZLE,HOOFTIP,FEATHERS,BEAK,FOOT,COMB};
static const uint8_t maps[][5]={
    {CHEST,RUMP,FLANK,BACK,BELLY},
    {FACE,CHEST,CHEEK,BACK,BELLY},
    {SNOUT,LIP,LIP,CHEST,LIP},
    {HOOF,HOOF,HOOF,FLANK,BELLY},
    {WOOL,FELT,FELT,WOOL,FELT},{EWE,FELT,WOOL,WOOL,FELT},
    {SOCK,SOCK,SOCK,WOOL,BOOT},
    {GHAST,MOSSY,MOSSY,MOSSY,MOSSY},{COAT,COAT,COAT,COAT,BOOT},
    {MOSSY,COAT,MOSSY,MOSSY,MOSSY},{BOOT,BOOT,BOOT,BOOT,BOOT},
    {INKLEG,CRAWL,INKLEG,CRAWL,INKLEG},{FANG,INKLEG,INKLEG,INKLEG,INKLEG},
    {INKLEG,INKLEG,INKLEG,INKLEG,INKLEG}
};
// The depth row is dead between terrain traversal and the next scan.
// Reuse its first 72 bytes for the eight camera-space vertices.
#define verts ((vec *)hits)
// During a swing, reuse the animated cuboids without drawing them.
// In camera space the crosshair ray is (0,0,t). Clip its interval
// against the three pairs of planes of each box, in Q8 block units.
static int swingLimit;
static void pick_part(const vec *v){
    int near=32,far=swingLimit;
    int x=v[0].x>>3,y=v[0].y>>3,z=v[0].z>>3;
    for(int i=1;i<=4;i*=2){
        int a=(v[i].x-v[0].x)>>3;
        int b=(v[i].y-v[0].y)>>3;
        int c=(v[i].z-v[0].z)>>3;
        int lo=a*x+b*y+c*z;
        int hi=lo+a*a+b*b+c*c;
        if(!c){
            if(lo>0 || hi<0)return;
            continue;
        }
        if(c<0){int tmp=lo;lo=-hi;hi=-tmp;c=-c;}
        if(lo>far*c || hi<near*c)return;
        if(lo>near*c)near=(lo+c-1)/c;
        if(hi<far*c)far=hi/c;
        if(near>far)return;
    }
    swingLimit=near;
}
static void drawPart(int sx,int sy,int sz,int part){
    if(swingLimit){pick_part(verts);return;}
    const vec *v=verts;
    if(!projectBox(v,corners,f>>1))return;
    const uint8_t (*art)[64]=skin;
    const uint8_t *m;
    if(part>=HIDE){art=pasture;m=pastureMap[part-HIDE];}
    else m=maps[part];
    if(sx>0)face(3,7,5,1,m[0]);
    if(sx<0 && part!=NOSE)face(6,2,0,4,m[1]);
    if(sz>0)face(7,6,4,5,m[2]);
    if(sz<0)face(3,2,0,1,m[2]);
    if(sy>0)face(3,7,6,2,m[3]);
    if(sy<0)face(0,4,5,1,m[4]);
}
static void box(vec base,vec dx,vec dy,vec dz,int sx,int sy,int sz,int part){
    boxVerts(verts,base,dx,dy,dz);
    drawPart(sx,sy,sz,part);
}
static int which(int a,int lo,int hi){
    return a>hi?1:a<lo?-1:0;
}
static void body(void){
    box(point(-8,6,-5),mul(axis[0],16),mul(axis[1],8),mul(axis[2],10),
        which(viewX,-128,128),which(viewY,96,224),which(viewZ,-80,80),TORSO);
}
static void nose(void){
    box(point(14,9,-2),axis[0],mul(axis[1],3),mul(axis[2],4),
        which(viewX,224,240),which(viewY,144,192),which(viewZ,-32,32),NOSE);
}
static void head(void){
    // Facing away, the head hides the muzzle unless the cheek or top
    // is sufficiently foreshortened to see around its edge.
    if(viewX<=224 && (mag(viewZ)>512-viewX*2 || viewY>1152-viewX*4 || viewY<viewX-112))nose();
    box(point(6,8,-4),mul(axis[0],8),mul(axis[1],8),mul(axis[2],8),
        which(viewX,96,224),which(viewY,128,256),which(viewZ,-64,64),HEAD);
    if(viewX>224)nose();
}
static void part(int x,int y,int z,int w,int h,int d,int material){
    partVerts(verts,x,y,z,w,h,d);
    drawPart(
        which(viewX,x*16,(x+w)*16),which(viewY,y*16,(y+h)*16),
        which(viewZ,z*16,(z+d)*16),material);
}
static void zombie(int stride){
    int sign=viewZ<0?1:-1;
    for(int i=0;i<2;i++){
        part(-2+stride*sign,0,sign*2-2,4,10,4,TROUSER);
        sign=-sign;
    }
    part(-1,16+stride*sign/2,sign*6-2,11,4,4,ARMS);
    part(-2,10,-4,5,11,8,JACKET);
    part(-3,21,-4,8,8,8,UNDEAD);
    part(-1,16-stride*sign/2,-sign*6-2,11,4,4,ARMS);
}
static void spider(int stride){
    int sign=viewZ<0?1:-1;
    for(int side=0;side<2;side++){
        if(side){
            if(viewX<0)part(3,2,-4,7,6,8,MANDIBLE);
            part(-9,2,-5,12,7,10,ABDOMEN);
            if(viewX>=0)part(3,2,-4,7,6,8,MANDIBLE);
        }
        for(int i=0;i<4;i++){
            int phase=(i&1)?stride:-stride;
            part(-8+5*i+phase*sign/2,0,sign>0?4:-11,2,4+(phase>0),7,CLAW);
        }
        sign=-sign;
    }
}
static void hen(int stride,bool rest){
    int lead=viewZ<0?1:-1;
    for(int i=0;i<2;i++){
        part(-1+stride*lead,0,lead*2-1,2,4,2,FOOT);
        lead=-lead;
    }
    int h=rest?5:8+(stride==0);
    // Draw the far part first when the bird turns away.
    if(viewX<64)part(2,h,-3,6,6,6,BEAK);
    part(-6,3,-4,10,7,8,FEATHERS);
    if(viewX>=64)part(2,h,-3,6,6,6,BEAK);
    if(viewX>128 || mag(viewZ)>256)part(8,h+1,-2,2,2,4,FOOT);
    if(viewY>h*16+96 || viewX>=128)part(3,h+6,-1,4,2,2,COMB);
}
static void solid(const model_t *s){
    const pig_t *p=s->animal;
    int yaw=ANG_IDX(p->dir*45-cam->yaw);
    int si=sine(yaw),co=cosine(yaw);
    // Keep three fractional bits until the final perspective divide.
    // Rounding a single 1/16-block axis before multiplying by the
    // torso length otherwise moves the far end as the camera turns.
    si=(si+4)>>3;co=(co+4)>>3;
    axis[0]=(vec){si,q10(co,sp),q10(co,cp)};
    axis[1]=(vec){0,-((cp+4)>>3),(sp+4)>>3};
    axis[2]=(vec){co,-q10(si,sp),-q10(si,cp)};
    origin=(vec){s->side*8,-s->up*8,s->d*8};
    origin=add(origin,mul(axis[1],-8));
    viewX=s->fw;viewY=cam->y-p->y*256;viewZ=s->rt;
    int stride=p->rest?0:((p->phase<128?p->phase:255-p->phase)-64)/21;
    if(p->type==ZOMBIE){zombie(stride);return;}
    if(p->type==SPIDER){spider(stride);return;}
    if(p->type==HEN){hen(stride,p->rest==1);return;}
    int x0=viewX<0?5:-5;
    // Two rigid pairs rotate around the hips at (+/-5,6,+/-3).
    // sin and cos in Q7 for the seven poses, from -28 to +28 degrees.
    static const int8_t swing[]={-60,-41,-21,0,21,41,60};
    static const uint8_t lift[]={113,121,126,128,126,121,113};
    int sn=swing[stride+3],cs=lift[stride+3];
    vec footZ=mul(axis[2],4);
    for(int pair=0;pair<2;pair++){
        int r=pair?sn:-sn;
        // Rotate the width as well as the length. Axis components
        // already use units of 1/128 model pixel.
        vec side,shin;
        #define rotate(k) side.k=(axis[0].k*cs+axis[1].k*r+16)>>5; \
            shin.k=((axis[1].k*cs-axis[0].k*r)*6+64)>>7
        rotate(x);rotate(y);rotate(z);
        #undef rotate
        vec heel={-shin.x-(side.x>>1),-shin.y-(side.y>>1),-shin.z-(side.z>>1)};
        for(int i=0;i<2;i++){
            int x=i?-x0:x0,z=((x<0)==pair)?-3:3;
            int dx=viewX-x*16,dy=viewY-96;
            box(add(point(x,6,z-2),heel),side,shin,footZ,
                which(dx*cs+dy*r,-4096,4096),dy*cs-dx*r < -12288?-1:0,
                which(viewZ,z*16-32,z*16+32),p->type==COW?HOOFTIP:p->type==SHEEP?SOCKS:LEG);
        }
    }
    if(menuEdges)sample_keys();
    if(p->type==COW){
        int h=p->rest==1?5:11;
        if(viewX<112)part(5,h,-4,8,8,8,MUZZLE);
        part(-9,6,-6,17,11,12,HIDE);
        if(viewX>=112)part(5,h,-4,8,8,8,MUZZLE);
    }else if(p->type==SHEEP){
        if(viewX<112)part(5,9,-4,8,9,8,RAM);
        part(-8,5,-6,16,11,12,FLEECE);
        if(viewX>=112)part(5,9,-4,8,9,8,RAM);
    }else if(viewX<112){head();body();}
    else{body();head();}
}

// Walk grid boundaries up to the first hit. A low wall can protect a
// mob's feet without preventing a clear shot at its head.
static bool clear_swing(int distance){
    int cell[3]={pc.x>>8,pc.y>>8,pc.z>>8};
    int dir[3]={q10(cp,sy),sp,q10(cp,cy)};
    int gap[3]={pc.x&255,pc.y&255,pc.z&255};
    int next[3],step[3];
    for(int i=0;i<3;i++){
        int speed=mag(dir[i]);
        if(!speed){next[i]=65536;step[i]=0;continue;}
        int n=dir[i]<0?gap[i]:256-gap[i];
        next[i]=n*16384/speed;
        step[i]=4194304/speed;
    }
    while(!world_read(&world,cell[0],cell[1],cell[2])){
        int t=next[0]<next[1]?next[0]:next[1];
        if(next[2]<t)t=next[2];
        if(t>distance*16)return true;
        for(int i=0;i<3;i++)if(next[i]==t){
            cell[i]+=dir[i]<0?-1:1;
            next[i]+=step[i];
        }
    }
    return false;
}
static pig_t *aimed_mob(void){
    pigs_view(&pc,160,false);
    pig_t *target=NULL;
    swingLimit=641; // 2.5 blocks to the first surface, not the centre.
    for(int i=pigVisible-1;i>=0;i--){
        model_t *s=models+i;
        if(!s->animal->hp || s->d>1024 || mag(s->side)>320 || mag(s->up)>384)continue;
        int old=swingLimit;
        solid(s);
        if(swingLimit<old)target=pigs+(s->animal-pigs);
    }
    int distance=swingLimit;
    swingLimit=0;
    return target && clear_swing(distance)?target:NULL;
}

static void draw_models(void){
    pigMap=depth[0];
    for(int i=0;i<pigVisible;i++){
        if(i)sample_keys();
        pigDistance=models[i].dist;
        flashing=models[i].animal->rest==HURT;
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
// Transfer each HUD strip before reusing odd rows. During refinement
// the hidden page progressively loses its HUD, so retain the visible flags.
static uint32_t herdTime;
static bool coordStrip,infoStrip,rateStrip,tableStrip;
static void animate(bool full){
    project();
    uint8_t *page=(uint8_t*)gfx_vbuffer;
    uint8_t *display=page==gfx_vram?gfx_vram+76800:gfx_vram;
    int t=pigTop<oldTop?pigTop:oldTop;
    int b=pigBottom>oldBottom?pigBottom:oldBottom;
    oldTop=pigTop;oldBottom=pigBottom;
    if(full){
        coordStrip=!page[4*320+4];
        infoStrip=!page[20*320+4];
        rateStrip=!page[38*320+4];
        tableStrip=!page[190*320+113];
        t=0;b=240;
    }
    if(t>=b)return;
    for(int y=t;y<b;y+=2){
        uint8_t *row=page+320*y;
        if(full && (y>=190 || y<52 || (y>=114 && y<=124) || (y>=132 && y<=136)))
            memcpy(display+320*y,row,640);
        memcpy(row+320,row,320);
    }
    pigOut=page+320;
    pigRowStep=-1;
    draw_models();
    for(int y=t;y<b;y+=2){
        if(!(y&15))sample_keys();
        uint8_t *out=display+320*y,*in=page+320*y+320;
        int left=320,right=320;
        if(y>=206){left=y>=216 && y<234?6:88;right=232;}
        else if(y>=114 && y<=124){left=154;right=166;}
        else if(y>=190 && y<204 && tableStrip){left=113;right=207;}
        else if(y>=132 && y<=136 && miningStage){left=142;right=178;}
        else if(y>=4 && y<18 && coordStrip){left=4;right=304;}
        else if(y>=38 && y<52 && rateStrip){left=4;right=180;}
        else if(y>=20 && y<34 && (flying || infoStrip)){
            left=infoStrip?4:265;right=flying?304:169;
        }
        publish(out,in,0,left);
        publish(out,in,right,320-right);
    }
}
void pigs_present(void){
    herdTime=clock();
    animate(true);
}
void pigs_refine(void){
    uint32_t now=clock();
    uint32_t elapsed=now-herdTime;
    if(elapsed<3072)return;
    // Bound catch-up and keep the renderer making forward progress
    // even when a close pig fills the screen.
    int ticks=elapsed>=8192?8:(int)(elapsed>>10);
    herdTime=now-(elapsed&1023);
    unsigned mark=sunTime>>6;
    int hp=hearts;
    pigs_step(ticks);
    if(mark!=(sunTime>>6) || hp!=hearts){
        uint8_t *page=(uint8_t*)gfx_vbuffer;
        status(page==gfx_vram?gfx_vram+76800:gfx_vram);
    }
    if(pigCount)animate(false);
}
void pigs_idle(void){
    if(pigCount)animate(true);
    else herdTime=clock();
    while(hearts && !sample_keys()){
        if((uint32_t)clock()-herdTime<3072)delay(4);
        else pigs_refine();
    }
}
