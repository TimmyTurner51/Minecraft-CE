// Standalone diagnostic. Compile with worldgen.c and slide.asm and inspect _report in CEmu.
#include <string.h>
#include <time.h>
#include "worldgen.h"
world_t world,ref;
volatile struct { uint32_t cold,xstep,zstep,both,climb; uint8_t result; } report;
static bool same(void){
    ref.ready=false;
    world_follow(&ref,world.x0+SIDE/2,world.y0+LAYERS/2,world.z0+SIDE/2);
    return memcmp(ref.cells,world.cells,sizeof ref.cells)==0 &&
        memcmp(ref.bounds,world.bounds,sizeof ref.bounds)==0;
}
#define MEASURE(f,x,y,z) do{clock_t t=clock();world_follow(&world,x,y,z);report.f=clock()-t;}while(0)
static uint8_t verify(void){
    world_new(84);
    MEASURE(cold,77,42,-104);
    ref=world;
    world_new(789012);
    world_follow(&world,77,42,-104);
    if(!memcmp(world.cells,ref.cells,sizeof ref.cells))return 1;
    world_new(84);
    world_follow(&world,77,42,-104);
    if(memcmp(world.cells,ref.cells,sizeof ref.cells))return 2;
    MEASURE(xstep,78,42,-104);
    if(!same())return 3;
    MEASURE(zstep,78,42,-105);
    if(!same())return 4;
    MEASURE(both,77,42,-104);
    if(!same())return 5;
    MEASURE(climb,77,45,-104);
    if(!same())return 6;
    world_follow(&world,0,127,0);
    if(!world_write(&world,0,127,0,5)||world_read(&world,0,128,0)!=255)return 7;
    world_follow(&world,0,0,0);
    if(!world_write(&world,0,0,0,0)||world_read(&world,0,-1,0)!=255)return 8;
    world_follow(&world,32767,64,32767);
    if(!same()||world_read(&world,32768,64,32767)!=255)return 9;
    world_follow(&world,-32768,64,-32768);
    if(!same()||world_read(&world,-32769,64,-32768)!=255)return 10;
    world_follow(&world,0,127,0);
    if(world_read(&world,0,127,0)!=5||!world_write(&world,0,127,0,0))return 11;
    world_follow(&world,0,0,0);
    if(world_read(&world,0,0,0)!=0||!world_write(&world,0,0,0,6)||editCount)return 12;
    for(int i=0;i<EDIT_LIMIT;i++)if(!world_write(&world,i%25-12,0,i/25-12,0))return 13;
    if(world_write(&world,12,0,12,0)||!editFull)return 14;
    if(!world_write(&world,-12,0,-12,6)||!world_write(&world,12,0,12,0)||editFull)return 15;
    world_follow(&world,1,0,1);
    if(!same()||editCount!=EDIT_LIMIT)return 16;
    world_new(0);
    if(editCount||editFull||world.ready)return 17;
    // Compare a warm vertical slide with a cold window, including
    // the cabin roof, edits, cave bands, guard cells and mixed moves.
    for(int i=0;i<4;i++){
        int x=i==0?7:i==1?77:i==2?-32768:32767;
        int z=i==0?4:i==1?-104:i==2?32767:-32768;
        world_new(i==1?789012:84);
        world_follow(&world,x,54,z);
        if(!world_write(&world,x,50,z,5))return 18;
        static const uint8_t ys[]={51,48,45,42,39,23,12,29,37,41,43,46,55,67};
        for(unsigned j=0;j<sizeof ys;j++){
            world_follow(&world,x+(i==1 && (j&1)),ys[j],z);
            if(!same())return 19+j;
        }
    }
    return 0xA5;
}
int main(void){
    report.result=verify();
    for(;;){}
}
