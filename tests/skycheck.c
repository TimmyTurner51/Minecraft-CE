// Isolated diagnostic. Include render.c once to force the full DDA as a
// reference without adding a debug flag or a dispatch to the release.
#include "render.c"
world_t world;
player_t pc;
bool flying;
bool sample_keys(void){return false;}
void start_scan(void){}
bool poll_scan(void){return false;}
bool clear_pending(void){return false;}
volatile uint8_t report[2];

static bool match(uint8_t zoom){
    opaqueBar=true;
    if(!render_scene(&pc,&world,zoom,false))return false;
    opaqueBar=false;
    uint8_t *first=(uint8_t*)gfx_vbuffer;
    gfx_SwapDraw();
    // A ceiling at 255 forces traversal for every row in the second run.
    uint8_t saved=minCap;
    minCap=255;
    // Mark the entire jump volume occupied, forcing the original DDA.
    memset(regions,255,sizeof regions);
    if(!render_scene(&pc,&world,zoom,false))return false;
    minCap=saved;
    prepare_regions(&world,pc.y>>8);
    uint8_t *second=(uint8_t*)gfx_vbuffer;
    if(memcmp(first,second,320*207))return false;
    for(int y=207;y<240;y++){
        int i=y*320;
        if(memcmp(first+i,second+i,88) || memcmp(first+i+232,second+i+232,88))return false;
    }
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
    // Exercise both jump lengths, table refresh, guard layers and
    // the distant rejection before and after a high edit.
    world_new(84);
    for(int j=0;j<12;j++){
        pc=(player_t){77*256+(j*113&255),(50-j%8)*256+128,-104*256+(j*71&255),j*31,-20};
        opt_fov_deg=j%3==0?120:j%3==1?84:60;
        opt_render_distance=j%4==0?2:14;
        if(!match(j==4?2:8))return 10;
    }
    pc=(player_t){77*256+128,50*256+128,-104*256+128,0,0};
    opt_fov_deg=84;
    if(!match(8)||!world_write(&world,77,50,-92,3)||!match(8))return 11;
    // Toggle the 5px resolve path and cross the pitch threshold.
    for(int j=0;j<8;j++){
        pc.pitch=j&1?-39:-40-j*7;
        pc.yaw=43*j;
        opt_fov_deg=j&2?60:120;
        if(!match(8) || zoom!=(j&1?8:10))return 12;
    }
    return 0xa5;
}
int main(void){
    gfx_Begin();gfx_SetDrawBuffer();
    init_trig_tables();init_tiles();init_options();
    report[0]=verify();
    for(;;){}
}
