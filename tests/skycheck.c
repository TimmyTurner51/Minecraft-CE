// Isolated diagnostic. Include render.c once to force the full DDA as a
// reference without adding a debug flag or a dispatch to the release.
#include "render.c"
world_t world;
player_t pc;
bool sample_keys(void){return false;}
bool clear_pending(void){return false;}
volatile uint8_t report[2];

static bool match(uint8_t zoom){
    if(!render_scene(&pc,&world,zoom,false))return false;
    void *first=gfx_vbuffer;
    gfx_SwapDraw();
    // A ceiling at 255 forces traversal for every row in the second run.
    uint8_t saved=minCap;
    minCap=255;
    if(!render_scene(&pc,&world,zoom,false))return false;
    minCap=saved;
    if(memcmp(first,gfx_vbuffer,320*240))return false;
    report[1]++;
    return true;
}
static bool grid(int left,int front){
    relief_fill(&relief[0][0],left,front);
    for(int a=left;a<left+32;a++)for(int b=front;b<front+32;b++){
        int x=a*4,z=b*4;
        uint8_t y=x< -32768||x>32767||z< -32768||z>32767?0:world_surface(x,z)+1;
        if(relief[b&31][a&31]!=y)return false;
    }
    return true;
}
static uint8_t verify(void){
    world_new(84);
    if(!grid(-19,-31)||!grid(8175,-8208))return 1;
    pc=(player_t){128,82*256+128,128,0,0};
    if(!match(8)||hasBestFace)return 2;
    if(!world_write(&world,0,82,5,5)||!match(8)||!hasBestFace||selectedBlockZ!=5)return 3;
    if(!world_write(&world,0,82,5,0)||!match(8)||hasBestFace)return 4;
    // Sparse elevated blocks on both axes, rectangular seams and diagonals.
    for(int i=-14;i<=14;i++){
        if(!world_write(&world,i,81+(i&3),10,6))return 5;
        if(!world_write(&world,-5,80+(i&7),i,3))return 6;
    }
    for(int j=0;j<16;j++){
        pc.yaw=(j*67)%360;
        pc.pitch=(j*19)%61-30;
        pc.x=(j&1)?255:0;
        pc.z=(j&2)?255:0;
        opt_fov_deg=(j&1)?60:120;
        opt_render_distance=(j&2)?14:8;
        if(!match(j==5?4:8))return 7;
    }
    world_new(789012);
    if(!grid(-7,5))return 8;
    for(int j=0;j<7;j++){
        pc=(player_t){(77+j)*256+127,(47+j)*256+128,-104*256+128,j*45,-17};
        opt_fov_deg=84;opt_render_distance=14;
        if(!match(8))return 9;
    }
    return 0xa5;
}
int main(void){
    gfx_Begin();gfx_SetDrawBuffer();
    init_trig_tables();init_tiles();init_options();
    report[0]=verify();
    for(;;){}
}
