#include "worldgen.h"
#include "blocks.h"
#include <string.h>

// Edits use absolute coordinates. Restoring the generated voxel frees its slot.
edit_t edits[EDIT_LIMIT];
unsigned worldSeed;
bool ceilingDirty;
static int lastI,lastK,groveX,groveZ;
static int h00,h01,h10,h11;
static int cx,cz,top;
static unsigned grove;
void world_new(unsigned seed){
    worldSeed=seed;
    lastI=groveX=100000;
    world.ready=false;
    editCount=0;
    editFull=false;
}
int editCount;
bool editFull;
static int magnitude(int n){return n<0?-n:n;}
// Fixed 24-bit arithmetic on the CE. Sampling depends only on the seed and
// signed world coordinates, so revisiting an unloaded region is deterministic.
static unsigned noise(int x,int z){
    unsigned h=worldSeed ^ ((unsigned)x*13751u+(unsigned)z*29173u+17331u);
    h^=h>>9; h*=0x45d9fu; h^=h>>11; h*=317u;
    return h^(h>>9);
}
static int knot(int x,int z){return (int)(noise(x,z)&31)-13;}
static int hills(int x,int z){
    int i=x>>4,k=z>>4,u=x&15,v=z&15;
    if(i!=lastI||k!=lastK){
        lastI=i;lastK=k;
        h00=knot(i,k);h01=knot(i,k+1);
        h10=knot(i+1,k);h11=knot(i+1,k+1);
    }
    int a=h00*16+(h10-h00)*u;
    int b=h01*16+(h11-h01)*u;
    return (a*(16-v)+b*v+128)>>8;
}
static int track(int z){return 7-((1-z+2)/5);}
static int ground(int x,int z){
    int base=BASE_Y+8;
    if((unsigned)x<16 && (unsigned)z<16)
        return base+(x<=3&&z>=6)+(z>=13&&x<7);
    // Feather elevation into the starting meadow and the home trail.
    int dx=magnitude(x-7)-8,dz=magnitude(z-7)-8;
    int d=dx>dz?dx:dz;
    if(z<0&&z>=-64){
        int a=magnitude(x-track(z))-3;
        if(a< -48-z)a=-48-z;
        if(a<d)d=a;
    }
    if(d<=0)return base;
    int n=hills(x,z);
    if(d>=16)return base+n;
    return base+((n*d+8)>>4);
}
static bool canopy(uint8_t *v,int x,int z,int cx,int cz,int h){
    int dx=x-cx,dz=z-cz,d=dx*dx+dz*dz;
    if(d>5)return false;
    v[h+3]=v[h+4]=BLOCK_LEAVES;
    if(d<3)v[h+5]=BLOCK_LEAVES;
    if(!d)memset(v+h+1,BLOCK_TRUNK,4);
    return true;
}
static void village(uint8_t *v,int x,int z){
    if((z>2&&z<=9)&&(x==8||x==9))v[8]=BLOCK_DIRT;
    canopy(v,x,z,3,8,9);canopy(v,x,z,5,13,9);canopy(v,x,z,13,5,8);
    if(x>=8&&x<=12&&z>=9&&z<=13){
        v[8]=BLOCK_PLANK;
        for(int y=9;y<=11;y++){
            bool edge=x==8||x==12,end=z==9||z==13;
            if(!edge&&!end)continue;
            if(z==9&&x==10&&y<=10)continue;
            if(y==10&&((edge&&z==11)||(end&&(x==9||x==11))))continue;
            v[y]=(edge&&end)?BLOCK_TRUNK:y==9?BLOCK_STONE:BLOCK_PLANK;
        }
    }
    if(x>=7&&x<=13&&z>=8&&z<=14){
        int roof=14-magnitude(x-10);
        v[roof]=BLOCK_TRUNK;
        if(z==9||z==13)for(int y=12;y<roof;y++)v[y]=BLOCK_PLANK;
    }
    if((x==5||x==6)&&z==6)v[9]=BLOCK_GRASS;
    if(x==5&&z==7)v[9]=v[10]=BLOCK_GRASS;
}
// Flag custom surfaces with bit 6 and buried leaves with bit 7.
static int generate(uint8_t *v,int x,int z,int h){
    memset(v,BLOCK_STONE,h-2);
    v[h-2]=v[h-1]=BLOCK_DIRT;
    v[h]=BLOCK_GRASS;
    memset(v+h+1,0,HEIGHT-h-1);
    // Deep hollows pass through cell boundaries. Keep a solid bottom layer.
    int floor=14+((h-40)>>1);
    int span=3-((magnitude(((x+z+(int)(worldSeed&31))&31)-16))>>1);
    if(span>0)memset(v+floor,0,span+1);
    if((unsigned)x<16 && (unsigned)z<16){village(v+BASE_Y,x,z);return 64;}
    // The trail follows the reverse of the spawn heading through three gates.
    if(z<0&&z>=-48){
        int dist=magnitude(x-track(z));
        if(dist<=3){
            if(dist<=1)v[BASE_Y+8]=BLOCK_DIRT;
            if((z==-8||z==-24||z==-40)&&dist<=2){
                if(dist==2)memset(v+BASE_Y+9,BLOCK_STONE,3);
                v[BASE_Y+12]=BLOCK_TRUNK;
            }
            return 64;
        }
    }
    // A jittered tree per populated 8x8 grove. Canopies fit inside the grove.
    int gx=x>>3,gz=z>>3;
    if(gx!=groveX||gz!=groveZ){
        groveX=gx;groveZ=gz;grove=noise(gx,gz);
        if((grove&7)<5){
            cx=gx*8+2+((grove>>4)&3);
            cz=gz*8+2+((grove>>7)&3);
            top=ground(cx,cz);
        }
    }
    unsigned s=grove;
    if((s&7)<5){
        if(canopy(v,x,z,cx,cz,top))return top+3<h?192:64;
    }else if((s&31)==7){
        int dx=magnitude((x&7)-4),dz=magnitude((z&7)-4);
        if(dx+dz<=2){
            int high=2+(int)((s>>8)&1)-(dx+dz)/2;
            memset(v+h,BLOCK_STONE,high);
            return 64;
        }
    }
    return 0;
}
static bool inside(const world_t *w,int x,int z){
    return (unsigned)(x-w->x0)<SIDE && (unsigned)(z-w->z0)<SIDE;
}
static bool valid(int x,int y,int z){
    return x>=-32768&&x<=32767&&z>=-32768&&z<=32767&&(unsigned)y<HEIGHT;
}
static void column(world_t *w,int i,int k){
    uint8_t *v=w->cells+i*STRIDE_X+k*STRIDE_Z+1;
    int x=w->x0+i-1,z=w->z0+k-1;
    if(valid(x,0,z)){
        uint8_t full[HEIGHT];
        int h=ground(x,z);
        int special=generate(full,x,z,h);
        memcpy(v,full+w->y0,LAYERS);
        int last=64;
        while(last>h && !full[last])last--;
        if(special==64 && last==h && full[h]==BLOCK_GRASS)special=0;
        w->bounds[i*PAD+k]=(uint16_t)(h|special|(last<<8));
    }else{
        memset(v,255,LAYERS);
        w->bounds[i*PAD+k]=0;
    }
}
// Heights are 27..58. Bit 6 marks a custom surface. Keep the high
// byte untouched for the assembly skyline scanner. Above the deepest
// hollows a plain slice can be read straight from this material profile.
const uint8_t profile[HEIGHT+58]={
    [0 ... 55]=BLOCK_STONE, BLOCK_DIRT,BLOCK_DIRT,BLOCK_GRASS
};
// slide.asm calls back only where the slice might intersect a feature.
void special_slice(int x,int z,int h,int lo,int n,uint8_t *dst){
    uint8_t full[HEIGHT];
    generate(full,x,z,h);
    memcpy(dst,full+lo,n);
}
extern void slide(uint8_t *v,uint16_t *bounds,int lo,int hi,int n,int delta,int x,int z);
static void shift_y(world_t *w,int delta){
    int n=magnitude(delta),lo=w->y0+(delta>0?LAYERS-n:0);
    for(int i=1;i<=SIDE;i++)
        slide(w->cells+i*STRIDE_X+STRIDE_Z+1,w->bounds+i*PAD+1,
              lo,lo+n-1,n,delta,w->x0+i-1,w->z0);
}
void world_follow(world_t *w,int x,int y,int z){
    int dy=0;
    // Hysteresis avoids rebuilding on small changes of altitude.
    if(!w->ready || y<w->y0+9 || y>=w->y0+LAYERS-9){
        int bottom=y-LAYERS/2;
        if(bottom<0)bottom=0;
        if(bottom>HEIGHT-LAYERS)bottom=HEIGHT-LAYERS;
        dy=bottom-w->y0;
        w->y0=bottom;
    }
    int left=x-SIDE/2,front=z-SIDE/2;
    int dx=left-w->x0,dz=front-w->z0;
    if(w->ready&&!dx&&!dz&&!dy)return;
    ceilingDirty=true;
    if(w->ready&&dy){
        if(magnitude(dy)>=LAYERS||magnitude(dx)>1||magnitude(dz)>1)w->ready=false;
        else shift_y(w,dy);
    }
    w->x0=left;w->z0=front;
    if(!w->ready||magnitude(dx)>1||magnitude(dz)>1){
        memset(w->cells,255,sizeof w->cells);
        for(int i=1;i<=SIDE;i++)for(int k=1;k<=SIDE;k++)column(w,i,k);
        w->ready=true;
    }else{
        // Copy overlapping interior only. Guard planes are never shifted inward.
        if(dx){
            uint8_t *a=w->cells+STRIDE_X,*b=a+STRIDE_X;
            memmove(dx>0?a:b,dx>0?b:a,(SIDE-1)*STRIDE_X);
            uint16_t *u=w->bounds+PAD;
            memmove(dx>0?u:u+PAD,dx>0?u+PAD:u,(SIDE-1)*PAD*sizeof *u);
        }
        int enterX=dx>0?SIDE:1;
        int enterZ=dz>0?SIDE:1;
        for(int i=1;i<=SIDE;i++){
            if(dx&&i==enterX){
                for(int k=1;k<=SIDE;k++)column(w,i,k);
            }else if(dz){
                uint8_t *a=w->cells+i*STRIDE_X+STRIDE_Z,*b=a+STRIDE_Z;
                memmove(dz>0?a:b,dz>0?b:a,(SIDE-1)*STRIDE_Z);
                uint16_t *u=w->bounds+i*PAD+1;
                memmove(dz>0?u:u+1,dz>0?u+1:u,(SIDE-1)*sizeof *u);
                column(w,i,enterZ);
            }
        }
    }
    for(int i=0;i<editCount;i++){
        edit_t *e=edits+i;
        if((unsigned)(e->y-w->y0)<LAYERS && inside(w,e->x,e->z))w->cells[cell_index(w,e->x,e->y,e->z)]=e->id;
    }
}
uint8_t world_read(const world_t *w,int x,int y,int z){
    if((unsigned)(y-w->y0)>=LAYERS||!valid(x,y,z)||!w->ready||!inside(w,x,z))return 255;
    return w->cells[cell_index(w,x,y,z)];
}
bool world_write(world_t *w,int x,int y,int z,uint8_t id){
    if(id>BLOCK_TABLE||world_read(w,x,y,z)==255)return false;
    int i=0;
    while(i<editCount&&(edits[i].x!=x||edits[i].z!=z||edits[i].y!=y))i++;
    uint8_t original[HEIGHT];
    generate(original,x,z,ground(x,z));
    if(id==original[y]){
        if(i<editCount)edits[i]=edits[--editCount];
    }else{
        if(i==EDIT_LIMIT){editFull=true;return false;}
        if(i==editCount)editCount++;
        edits[i]=(edit_t){x,z,y,id};
    }
    editFull=false;
    ceilingDirty=true;
    w->cells[cell_index(w,x,y,z)]=id;
    return true;
}


int world_surface(int x,int z){return ground(x,z);}

// Fill the distant grid in 16-block patches. Four-block sampling makes
// bilinear interpolation exact with a denominator of 16. Preserve the
// generator's special terrain around the cabin, trail and world edges.
void relief_fill(uint8_t *map,int left,int front){
    for(int i=left>>2;i<=(left+31)>>2;i++){
        for(int k=front>>2;k<=(front+31)>>2;k++){
            int x=i*4,z=k*4;
            int u0=left>x?left-x:0,u1=left+32<x+4?left+32-x:4;
            int v0=front>z?front-z:0,v1=front+32<z+4?front+32-z:4;
            if((i>=-3 && i<=1 && k>=-4 && k<=1) ||
               (unsigned)(i+2048)>=4096 || (unsigned)(k+2048)>=4096){
                for(int u=u0;u<u1;u++)for(int v=v0;v<v1;v++){
                    int xx=(x+u)*4,zz=(z+v)*4;
                    map[((z+v)&31)*32+((x+u)&31)]=valid(xx,0,zz)?ground(xx,zz)+1:0;
                }
                continue;
            }
            int a=knot(i,k),b=knot(i+1,k),c=knot(i,k+1),d=knot(i+1,k+1);
            for(int v=v0;v<v1;v++){
                int h=a*4+v*(c-a);
                int slope=b*4+v*(d-b)-h;
                int f=h*4+u0*slope+8+(BASE_Y+9)*16;
                uint8_t *dst=map+((z+v)&31)*32+(x&31);
                for(int u=u0;u<u1;u++,f+=slope)dst[u]=f>>4;
            }
        }
    }
}
