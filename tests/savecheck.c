// CEmu-only test. Build this as main with worldgen.c, inventory.c, texture.c,
// save.c, the project headers, and -DSAVE_TEST in an empty emulator image.
#include <fileioc.h>
#include <graphx.h>
#include <time.h>
#include "save.h"
#include "inventory.h"
#ifndef SAVE_TEST
#error Use an isolated emulator build
#endif
player_t pc;
world_t world;
volatile struct {
    uint32_t nearbySave,nearbyLoad,farSave,farLoad;
    uint16_t nearbyBytes,farBytes;
    uint8_t result;
} report;
static int check(void){
    world_new(999999);
    pc=(player_t){1920,10906,352,350,-45};
    init_hotbar();hotbarSlot=2;hotbarVals[7]=27;
    editCount=EDIT_LIMIT;
    // 512 cells in neighboring serpentine rows.
    for(int i=0;i<EDIT_LIMIT;i++){
        int row=i/32,a=i%32;
        edits[i]=(edit_t){(row&1)?31-a:a,row,80,1+i%6};
    }
    clock_t t=clock();
    if(save_game()!=SAVE_OK)return 1;
    report.nearbySave=clock()-t;report.nearbyBytes=saveBytes;
    if(saveBytes!=35+6+2*(EDIT_LIMIT-1))return 2;
    world_new(123);pc.x=0;hotbarSlot=0;init_hotbar();
    t=clock();
    if(!load_game())return 3;
    report.nearbyLoad=clock()-t;
    if(pc.x!=1920||pc.pitch!=-45||hotbarSlot!=2||hotbarVals[7]!=27||editCount!=EDIT_LIMIT)return 4;
    for(int i=0;i<EDIT_LIMIT;i++){
        int row=i/32,a=i%32;
        edit_t e=edits[i];
        if(e.x!=((row&1)?31-a:a)||e.z!=row||e.y!=80||e.id!=1+i%6)return 5;
    }
    world_new(183);
    editCount=EDIT_LIMIT;
    for(int i=0;i<EDIT_LIMIT;i++)edits[i]=(edit_t){(i&1)?32767:-32768,i-256,127,6};
    t=clock();
    if(save_game()!=SAVE_OK)return 6;
    report.farSave=clock()-t;report.farBytes=saveBytes;
    if(saveBytes!=35+6*EDIT_LIMIT)return 7;
    world_new(33);
    t=clock();
    if(!load_game())return 8;
    report.farLoad=clock()-t;
    if(worldSeed!=183||editCount!=EDIT_LIMIT)return 9;
    for(int i=0;i<EDIT_LIMIT;i++){
        edit_t e=edits[i];
        if(e.x!=((i&1)?32767:-32768)||e.z!=i-256||e.y!=127||e.id!=6)return 10;
    }
    // Simulate an interrupted replacement of the second test snapshot.
    uint8_t f=ti_Open("T4S1B","w");
    if(!f||ti_Write("M4S1",1,4,f)!=4||!ti_Close(f))return 11;
    if(!load_game()||worldSeed!=999999||edits[511].y!=80)return 12;
    // Legacy snapshot restored above. Exercise the new slots and stone.
    if(room_for(6)!=0)return 13;
    collect(0,6);
    transfer(0,PACK+2);
    if(hotbarVals[2]!=6||hotbarVals[7]!=1||pack[0].id!=3||pack[0].count!=27)return 14;
    pack[26]=(stack_t){3,48};
    transfer(0,26);
    if(pack[26].count!=64||pack[0].count!=11||room_for(3)!=0)return 15;
    transfer(0,20);
    if(pack[0].id||pack[20].count!=11)return 16;
    if(save_game()!=SAVE_OK||saveBytes!=35+6+2*(EDIT_LIMIT-1)+9)return 17;
    init_hotbar();
    if(!load_game()||hotbarVals[2]!=6||hotbarVals[7]!=1||
       pack[0].id||pack[20].count!=11||pack[26].id!=3||pack[26].count!=64)return 18;
    for(int i=0;i<PACK;i++)pack[i]=(stack_t){1,64};
    if(room_for(1)!=-1||room_for(4)!=-1||room_for(6)!=PACK+2)return 19;
    if(save_game()!=SAVE_OK||saveBytes!=35+6+2*(EDIT_LIMIT-1)+59)return 20;
    init_hotbar();
    if(!load_game()||room_for(1)!=-1)return 21;
    return 0xA5;
}
int main(void){
    gfx_Begin();gfx_SetDrawBuffer();
    report.result=check();
    gfx_End();
    for(;;){}
}
