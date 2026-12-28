// Standalone CE diagnostic. Build as main.c with physics.c and worldgen.c.
// Byte 0 is A5 on success, or the number of the failed assertion.
#include "player.h"
#include "blocks.h"
world_t world;
player_t pc;
volatile uint8_t report[2];
#define CHECK(x) do{report[1]++; if(!(x))return report[1];}while(0)
#define TICK(x,z,n) player_physics(&pc,x,z,0,false,false,false,n)
#define FLOOR (42*256+154)
static bool at(int x,int z){
    pc=(player_t){x*256+128,FLOOR,z*256+128,0,0};
    return player_arrive(&pc,false,false);
}
static uint8_t run(void){
    world_new(84);
    CHECK(at(7,1) && grounded && !flying);
    CHECK(player_inside(&pc,7,41,1) && player_inside(&pc,7,42,1));
    CHECK(!player_inside(&pc,7,40,1) && !player_inside(&pc,7,43,1));
    player_physics(&pc,0,0,0,false,true,false,19);
    CHECK(!grounded && pc.y==FLOOR+361);
    player_physics(&pc,0,0,0,false,true,false,1);
    CHECK(pc.y==FLOOR+360); // no double jump
    TICK(0,0,20);
    CHECK(grounded && pc.y==FLOOR);
    // The 2-block-high door has just enough clearance.
    CHECK(at(10,8));
    TICK(0,32,20);
    CHECK(pc.z==11*256 && grounded);
    CHECK(at(11,8));
    TICK(0,32,10);
    CHECK(pc.z==9*256-77);
    TICK(-16,16,4);
    CHECK(pc.x==11*256+64 && pc.z==9*256-77);
    CHECK(at(10,9));
    player_physics(&pc,0,0,0,false,true,false,2);
    CHECK(pc.y==43*256-51);
    TICK(0,0,12);
    CHECK(grounded && pc.y==FLOOR);
    // Climb the one-block step on the left of the cabin approach.
    CHECK(at(6,5));
    TICK(0,20,12);
    CHECK(pc.z==6*256-77);
    player_physics(&pc,0,16,0,false,true,false,25);
    TICK(0,0,24);
    CHECK(grounded && pc.y==FLOOR+256 && (pc.z>>8)==6);
    player_physics(&pc,0,8,0,false,false,true,45);
    CHECK(grounded && pc.y==FLOOR+256 && pc.z<7*256+77);
    TICK(0,20,16);
    TICK(0,0,24);
    CHECK(grounded && pc.y==FLOOR);
    CHECK(at(7,1));
    player_physics(&pc,0,0,24,true,false,false,32);
    CHECK(flying && !grounded && pc.y==FLOOR+768);
    TICK(0,0,64);
    CHECK(pc.y==FLOOR+768);
    player_physics(&pc,0,0,0,true,false,false,64);
    CHECK(!flying && grounded && pc.y==FLOOR);
    CHECK(world_write(&world,7,40,1,0));
    TICK(0,0,24);
    CHECK(grounded && pc.y==FLOOR-256);
    CHECK(world_write(&world,7,40,1,BLOCK_GRASS));
    CHECK(player_arrive(&pc,false,true) && grounded && pc.y==FLOOR);
    // Flight respects the same walls and world boundaries as walking.
    CHECK(at(11,8));
    player_physics(&pc,0,32,0,true,false,false,10);
    CHECK(flying && pc.z==9*256-77);
    pc=(player_t){EDGE*256-128,100*256,0,0,0};
    CHECK(player_arrive(&pc,true,false));
    TICK(32,0,8);
    CHECK(pc.x==EDGE*256-77);
    pc=(player_t){-EDGE*256+128,100*256,0,0,0};
    CHECK(player_arrive(&pc,true,false));
    TICK(-32,0,8);
    CHECK(pc.x== -EDGE*256+77);
    pc=(player_t){128,HEIGHT*256-60,128,0,0};
    CHECK(player_arrive(&pc,true,false));
    player_physics(&pc,0,0,24,false,false,false,8);
    CHECK(pc.y==HEIGHT*256-51);
    return 0xA5;
}
int main(void){
    report[0]=run();
    for(;;){}
}
