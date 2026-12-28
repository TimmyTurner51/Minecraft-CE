#include "player.h"

// Half-open Q8 bounds. The camera remains at the same eye height as
// the original spawn. All voxel ranges below are inclusive.
enum { RADIUS=77, EYE=410, HEAD=51, JUMP=37, GRAVITY=2, TERMINAL=96 };
bool flying,grounded;
static int velocity;
typedef struct { int x0,x1,z0,z1,y0,y1; } box_t;

static void bounds(const player_t *p,box_t *b){
    b->x0=(p->x-RADIUS)>>8; b->x1=(p->x+RADIUS-1)>>8;
    b->z0=(p->z-RADIUS)>>8; b->z1=(p->z+RADIUS-1)>>8;
    b->y0=(p->y-EYE)>>8;    b->y1=(p->y+HEAD-1)>>8;
}
bool player_inside(const player_t *p,int x,int y,int z){
    box_t b;
    bounds(p,&b);
    return x>=b.x0 && x<=b.x1 && z>=b.z0 && z<=b.z1 && y>=b.y0 && y<=b.y1;
}

// During a frame the player stays within a few cells of the cached
// center. Treat world limits and any uncached space as solid.
static bool blocked(const box_t *b,int bottom,int top){
    if(bottom<world.y0 || top>=world.y0+LAYERS ||
       b->x0<world.x0 || b->x1>=world.x0+SIDE ||
       b->z0<world.z0 || b->z1>=world.z0+SIDE ||
       b->x0< -EDGE || b->x1>=EDGE || b->z0< -EDGE || b->z1>=EDGE)return true;
    const uint8_t *col=world.cells+cell_index(&world,b->x0,bottom,b->z0);
    int n=top-bottom;
    if(col[0] || col[n] || (n==2 && col[1]))return true;
    if(b->z1!=b->z0){
        const uint8_t *next=col+STRIDE_Z;
        if(next[0] || next[n] || (n==2 && next[1]))return true;
    }
    if(b->x1!=b->x0){
        col+=STRIDE_X;
        if(col[0] || col[n] || (n==2 && col[1]))return true;
        if(b->z1!=b->z0){
            col+=STRIDE_Z;
            if(col[0] || col[n] || (n==2 && col[1]))return true;
        }
    }
    return false;
}
static bool support(const player_t *p){
    if((p->y-EYE)&255)return false;
    box_t b;
    bounds(p,&b);
    return blocked(&b,b.y0-1,b.y0-1);
}

// Check the whole body when entering a world. Older point-camera
// saves can put the player's feet in the ground or inside a wall.
bool player_arrive(player_t *p,bool fly,bool hoverIfAir){
    player_t q=*p;
    if(q.x< -EDGE*256+RADIUS)q.x= -EDGE*256+RADIUS;
    if(q.z< -EDGE*256+RADIUS)q.z= -EDGE*256+RADIUS;
    if(q.x>EDGE*256-RADIUS)q.x=EDGE*256-RADIUS;
    if(q.z>EDGE*256-RADIUS)q.z=EDGE*256-RADIUS;
    if(q.y<EYE)q.y=EYE;
    if(q.y>HEIGHT*256-HEAD)q.y=HEIGHT*256-HEAD;
    for(;q.y<=HEIGHT*256-HEAD;q.y=((q.y-EYE)/256+1)*256+EYE){
        world_follow(&world,q.x>>8,q.y>>8,q.z>>8);
        box_t b;
        bounds(&q,&b);
        if(!blocked(&b,b.y0,b.y1)){
            *p=q;
            velocity=0;
            grounded=support(p);
            flying=fly || (hoverIfAir && !grounded);
            if(flying)grounded=false;
            return true;
        }
    }
    return false;
}

// Each 1/32-second tick is shorter than a voxel even at terminal
// velocity. Test the entering face, then clamp exactly at contact.
static void sideways(player_t *p,bool alongX,int step,bool guard){
    if(!step)return;
    int32_t *axis=alongX?&p->x:&p->z;
    int32_t old=*axis;
    int edge=step>0?RADIUS-1:-RADIUS;
    *axis+=step;
    int cell=(*axis+edge)>>8;
    if(cell!=((old+edge)>>8)){
        box_t b;
        bounds(p,&b);
        if(blocked(&b,b.y0,b.y1))
            *axis=step>0?(int32_t)cell*256-RADIUS:(int32_t)(cell+1)*256+RADIUS;
    }
    if(guard && !support(p))*axis=old;
}
static void vertical(player_t *p,int step){
    if(!step)return;
    int edge=step>0?HEAD-1:-EYE;
    int old=(p->y+edge)>>8;
    p->y+=step;
    int cell=(p->y+edge)>>8;
    if(cell!=old){
        box_t b;
        bounds(p,&b);
        if(blocked(&b,cell,cell)){
            p->y=step>0?cell*256-HEAD:(cell+1)*256+EYE;
            velocity=0;
            grounded=!flying && step<0;
        }
    }
}

void player_physics(player_t *p,int dx,int dz,int rise,bool toggle,bool jump,bool guard,int ticks){
    if(toggle){
        flying=!flying;
        velocity=0;
    }
    grounded=!flying && support(p);
    if(grounded){
        velocity=0;
        if(jump){velocity=JUMP;grounded=false;}
    }
    while(ticks--){
        bool safe=guard && grounded;
        sideways(p,true,dx,safe);
        sideways(p,false,dz,safe);
        if(flying){vertical(p,rise);continue;}
        if(grounded && (dx||dz))grounded=support(p);
        if(!grounded){
            if(!velocity)velocity=-1;
            vertical(p,velocity);
            if(!grounded && velocity> -TERMINAL){
                velocity-=GRAVITY;
                if(velocity< -TERMINAL)velocity=-TERMINAL;
            }
        }
    }
}
