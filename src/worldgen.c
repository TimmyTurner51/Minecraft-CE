#include "worldgen.h"
#include "blocks.h"
#include <string.h>

// Edits use absolute coordinates. Restoring the generated voxel frees its slot.
typedef struct { int16_t x,z; uint8_t y,id; } edit_t;
static edit_t edits[EDIT_LIMIT];
int editCount;
bool editFull;
static int magnitude(int n){return n<0?-n:n;}
static unsigned seed(int x,int z){
    unsigned h=(unsigned)x*13751u+(unsigned)z*29173u+17331u;
    h^=h>>7;
    h*=317u;
    return h^(h>>9);
}
static int wave(int n){return magnitude((n&31)-16);}
static int track(int z){return 7-((1-z+2)/5);}
static int ground(int x,int z){
    if((unsigned)x<16 && (unsigned)z<16)
        return 8+(x<=3&&z>=6)+(z>=13&&x<7);
    if(z<0&&z>=-48&&magnitude(x-track(z))<=3)return 8;
    // Triangular ridges at different scales, with a slower diagonal wave.
    int a=wave(x+(z>>2)),b=wave(z-(x>>2)),c=wave((x+z)>>1);
    return 6+((a+b+c)>>3);
}
static void canopy(uint8_t *v,int x,int z,int cx,int cz,int h){
    int dx=x-cx,dz=z-cz,d=dx*dx+dz*dz;
    if(d>5)return;
    v[h+3]=v[h+4]=BLOCK_LEAVES;
    if(d<3)v[h+5]=BLOCK_LEAVES;
    if(!d)memset(v+h+1,BLOCK_TRUNK,4);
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
static void generate(uint8_t *v,int x,int z){
    int h=ground(x,z);
    memset(v,BLOCK_STONE,h-2);
    v[h-2]=v[h-1]=BLOCK_DIRT;
    v[h]=BLOCK_GRASS;
    memset(v+h+1,0,HEIGHT-h-1);
    if((unsigned)x<16 && (unsigned)z<16){village(v,x,z);return;}
    // The trail follows the reverse of the spawn heading through three gates.
    if(z<0&&z>=-48){
        int dist=magnitude(x-track(z));
        if(dist<=3){
            if(dist<=1)v[8]=BLOCK_DIRT;
            if((z==-8||z==-24||z==-40)&&dist<=2){
                if(dist==2)memset(v+9,BLOCK_STONE,3);
                v[12]=BLOCK_TRUNK;
            }
            return;
        }
    }
    // A jittered tree per populated 8x8 grove. Canopies fit inside the grove.
    int gx=x>>3,gz=z>>3;
    unsigned s=seed(gx,gz);
    if((s&7)<5){
        int cx=gx*8+2+((s>>4)&3),cz=gz*8+2+((s>>7)&3);
        int top=ground(cx,cz);
        if(top<=10)canopy(v,x,z,cx,cz,top);
    }else if((s&31)==7){
        int dx=magnitude((x&7)-4),dz=magnitude((z&7)-4);
        if(dx+dz<=2){
            int high=2+(int)((s>>8)&1)-(dx+dz)/2;
            memset(v+h,BLOCK_STONE,high);
        }
    }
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
    if(valid(x,0,z))generate(v,x,z);
    else memset(v,255,HEIGHT);
}
void world_follow(world_t *w,int x,int z){
    int left=x-SIDE/2,front=z-SIDE/2;
    int dx=left-w->x0,dz=front-w->z0;
    if(w->ready&&!dx&&!dz)return;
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
        }
        int enterX=dx>0?SIDE:1;
        int enterZ=dz>0?SIDE:1;
        for(int i=1;i<=SIDE;i++){
            if(dx&&i==enterX){
                for(int k=1;k<=SIDE;k++)column(w,i,k);
            }else if(dz){
                uint8_t *a=w->cells+i*STRIDE_X+STRIDE_Z,*b=a+STRIDE_Z;
                memmove(dz>0?a:b,dz>0?b:a,(SIDE-1)*STRIDE_Z);
                column(w,i,enterZ);
            }
        }
    }
    for(int i=0;i<editCount;i++){
        edit_t *e=edits+i;
        if(inside(w,e->x,e->z))w->cells[cell_index(w,e->x,e->y,e->z)]=e->id;
    }
}
uint8_t world_read(const world_t *w,int x,int y,int z){
    if(!valid(x,y,z)||!w->ready||!inside(w,x,z))return 255;
    return w->cells[cell_index(w,x,y,z)];
}
bool world_write(world_t *w,int x,int y,int z,uint8_t id){
    if(id>BLOCK_STONE||world_read(w,x,y,z)==255)return false;
    int i=0;
    while(i<editCount&&(edits[i].x!=x||edits[i].z!=z||edits[i].y!=y))i++;
    uint8_t original[HEIGHT];
    generate(original,x,z);
    if(id==original[y]){
        if(i<editCount)edits[i]=edits[--editCount];
    }else{
        if(i==EDIT_LIMIT){editFull=true;return false;}
        if(i==editCount)editCount++;
        edits[i]=(edit_t){x,z,y,id};
    }
    editFull=false;
    w->cells[cell_index(w,x,y,z)]=id;
    return true;
}
