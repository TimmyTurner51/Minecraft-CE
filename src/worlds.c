#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "save.h"
#include "inventory.h"
#include "player.h"
#include "ui.h"

static const uint16_t digits[]={kb_Key0,kb_Key1,kb_Key2,kb_Key3,kb_Key4,kb_Key5,kb_Key6,kb_Key7,kb_Key8,kb_Key9};
enum { BACK=10,OK,LEFT,RIGHT,ERASE };
static int input(void){
    int key=-1;
    do{
        kb_Scan();
        if(kb_IsDown(kb_KeyClear)||kb_IsDown(kb_KeyPrgm))key=BACK;
        else if(kb_IsDown(kb_KeyEnter))key=OK;
        else if(kb_IsDown(kb_KeyDel))key=ERASE;
        else if(kb_IsDown(kb_KeyLeft))key=LEFT;
        else if(kb_IsDown(kb_KeyRight))key=RIGHT;
        else for(int j=0;j<10;j++)if(kb_IsDown(digits[j]))key=j;
        delay(5);
    }while(key<0);
    while(kb_AnyKey())delay(5);
    return key;
}
static void dialog(const char *heading,const char *detail){
    panel("Worlds");
    bevel(27,58,266,57,2,INK,CREAM);
    center(GOLD,160,72,heading);
    center(WHITE,160,93,detail);
}
static void message(const char *text){
    dialog("World storage",text);
    button(86,133,148,34,true);
    center(INK,160,146,"ENTER   Back");
    gfx_SwapDraw();input();
}
static bool confirm(const char *title,const char *detail){
    dialog(title,detail);
    button(28,133,128,34,true);button(164,133,128,34,false);
    center(INK,92,146,"ENTER   Yes");
    center(INK,228,146,"CLEAR   No");
    gfx_SwapDraw();return input()==OK;
}
static bool new_seed(void){
    unsigned value=0;int length=0;
    for(;;){
        panel("New world");
        center(UMBER,160,58,"Enter a seed of up to six digits");
        for(int i=0;i<6;i++)socket(59+34*i,83,32,i==length);
        gfx_SetTextScale(2,2);
        gfx_SetTextFGColor(WHITE);
        unsigned rest=value;
        for(int i=length-1;i>=0;i--){
            gfx_SetTextXY(67+34*i,91);
            gfx_PrintUInt(rest%10,1);rest/=10;
        }
        gfx_SetTextScale(1,1);
        center(UMBER,160,133,"Same seed, same terrain");
        button(65,152,190,28,length>0);
        center(INK,160,162,"ENTER   Start world");
        hint(0,0,"0-9","Seed");
        hint(1,0,"DEL","Erase");
        hint(0,1,"CLEAR","Cancel");
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return false;
        if(key==ERASE&&length){value/=10;length--;}
        if(key<10&&length<6){value=value*10+key;length++;}
        if(key==OK&&length){
            if(!confirm("Start a new world?","Unsaved changes will be lost."))return false;
            world_new(value);init_hotbar();hotbarSlot=0;player_init(&pc);
            return true;
        }
    }
}
void worlds_menu(void){
    while(kb_AnyKey())delay(5);
    for(;;){
        scan_slot();
        panel("Worlds");
        text_at(UMBER,25,48,"Playing seed ");gfx_PrintUInt(worldSeed,1);
        text_at(UMBER,184,48,"Edits ");gfx_PrintUInt(editCount,1);gfx_PrintString("/512");
        for(int i=0;i<3;i++){
            int x=24+i*92;
            button(x,65,88,27,i==saveSlot);
            text_at(INK,x+20,75,"Slot ");gfx_PrintUInt(i+1,1);
        }
        bevel(24,96,272,30,2,INK,CREAM);
        if(saveBytes){
            text_at(WHITE,36,107,"Seed ");gfx_PrintUInt(saveSeed,1);
            text_at(GOLD,188,107,"");gfx_PrintUInt(saveBytes,1);gfx_PrintString(" bytes");
        }else center(WHITE,160,107,"No save in this slot");
        static const char *const rows[]={"Save","Load","New world"};
        for(int i=0;i<3;i++){
            int x=24+i*92;
            button(x,134,88,45,false);
            box(2,x+35,139,18,14);
            text_at(WHITE,x+40,142,"");gfx_PrintUInt(i+1,1);
            center(INK,x+44,160,rows[i]);
        }
        hint(0,0,"< >","Change slot");
        hint(1,0,"CLEAR","Back");
        center(PAPER,160,224,"Save before you quit");
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return;
        if(key==LEFT)saveSlot=(saveSlot+2)%3;
        if(key==RIGHT)saveSlot=(saveSlot+1)%3;
        if(key==3&&new_seed())return;
        if(key==1){
            if(saveBytes&&!confirm("Replace this save?","The last good copy is kept."))continue;
            int status=save_game();
            if(status==SAVE_OK||status==SAVE_RAM){
                dialog(status==SAVE_OK?"Saved in Archive":"Saved in RAM",
                    status==SAVE_OK?"World saved successfully":"RAM resets erase this save.");
                text_at(INK,90,141,"Slot ");gfx_PrintUInt(saveSlot+1,1);
                gfx_PrintString("   ");gfx_PrintUInt(saveBytes,1);gfx_PrintString(" bytes");
                hint(0,0,"ENTER","Return");
                gfx_SwapDraw();input();return;
            }
            message(status==SAVE_CONFLICT?"Name in use. Try another slot.":"Save failed. Check free space.");
        }
        if(key==2){
            if(!saveBytes){message("No valid save in this slot.");continue;}
            if(!confirm("Load this slot?","Unsaved changes will be lost."))continue;
            if(load_game())return;
            message("Could not load this save.");
        }
    }
}
