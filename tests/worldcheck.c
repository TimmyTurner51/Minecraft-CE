// Build with worldgen.c as the only other translation unit, using CEdev.
// In CEmu inspect result at the map address. 0xA5 means all tests passed.
#include "worldgen.h"
#include <string.h>
volatile uint8_t result;
world_t world,ref;
static bool match(int x,int z){
    world_follow(&world,x,z);
    ref.ready=false;
    world_follow(&ref,x,z);
    return !memcmp(world.cells,ref.cells,sizeof world.cells);
}
static uint8_t verify(void){
    world_follow(&world,15,15);
    if(!world_write(&world,16,15,16,5))return 1;
    if(!match(16,16)||!match(15,16)||!match(15,15)||!match(16,14))return 2;
    if(world_read(&world,16,15,16)!=5)return 3;
    if(!match(0,0)||!match(-1,-1)||!match(-1,0)||!match(0,-1))return 4;
    if(!world_write(&world,-1,0,-1,0))return 5;
    if(!match(-16,-16)||!match(-17,-17)||!match(-16,-17))return 6;
    if(!match(32766,32766)||!match(32767,32767)||world_read(&world,32768,5,32767)!=255)return 7;
    if(!match(-32767,-32767)||!match(-32768,-32768)||world_read(&world,-32769,5,-32768)!=255)return 8;
    if(!match(0,0)||world_read(&world,-1,0,-1)!=0||world_read(&world,16,15,16)!=5)return 9;
    if(!world_write(&world,-1,0,-1,6)||!world_write(&world,16,15,16,0)||editCount)return 10;
    for(int i=0;i<EDIT_LIMIT;i++)if(!world_write(&world,(i>>5)-8,0,(i&31)-16,0))return 11;
    if(world_write(&world,10,0,0,0)||!editFull||world_read(&world,10,0,0)!=6)return 12;
    if(!world_write(&world,-8,0,-16,6)||!world_write(&world,10,0,0,0)||editFull)return 13;
    if(!match(1,1)||!match(0,0)||editCount!=EDIT_LIMIT)return 14;
    return 0xA5;
}
int main(void){
    result=verify();
    for(;;){}
}
