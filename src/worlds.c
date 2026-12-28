#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "save.h"
#include "inventory.h"
#include "player.h"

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
static void box(int color,int x,int y,int w,int h){
    gfx_SetColor(color);gfx_FillRectangle_NoClip(x,y,w,h);
}
static void label(int color,const char *s,int x,int y){
    gfx_SetTextFGColor(color);gfx_PrintStringXY(s,x,y);
}
static void panel(void){
    gfx_FillScreen(0);
    box(2,12,12,296,44);
    box(4,12,12,4,44);
    label(4,"WORLDS",25,20);label(5,"MCCE 0.10.0-dev.1",151,20);
    label(5,"Seed ",25,37);gfx_PrintUInt(worldSeed,1);
    label(5,"Edits ",173,37);gfx_PrintUInt(editCount,1);gfx_PrintString(" / 512");
}
static void message(const char *text){
    panel();label(5,text,23,104);
    label(4,"Press ENTER to return",23,183);
    gfx_SwapDraw();input();
}
static bool confirm(const char *title,const char *detail){
    panel();label(4,title,22,82);label(5,detail,22,108);
    label(5,"ENTER confirms   CLEAR cancels",22,184);
    gfx_SwapDraw();return input()==OK;
}
static bool new_seed(void){
    unsigned value=0;int length=0;
    for(;;){
        panel();
        label(5,"New seed   /   0 to 999999",24,76);
        box(2,23,96,274,40);
        gfx_SetTextScale(2,2);
        label(4,"",34,108);
        if(length)gfx_PrintUInt(value,length);
        else gfx_PrintString("_");
        gfx_SetTextScale(1,1);
        label(5,"Digits enter seed   DEL erases",23,156);
        label(5,"ENTER continues   CLEAR cancels",23,176);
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
        panel();
        label(4,"<   Slot ",24,72);gfx_PrintUInt(saveSlot+1,1);gfx_PrintString("   >");
        if(saveBytes){
            label(5,"Seed ",134,72);gfx_PrintUInt(saveSeed,1);
            label(5,"",134,86);gfx_PrintUInt(saveBytes,1);gfx_PrintString(" bytes");
        }else label(5,"No valid save",134,72);
        static const char *rows[]={"Save here","Load this slot","Start from a seed"};
        for(int i=0;i<3;i++){
            int y=105+29*i;
            box(2,18,y,284,25);box(3,18,y,29,25);
            label(4,"",28,y+9);gfx_PrintUInt(i+1,1);
            label(5,rows[i],58,y+9);
        }
        label(5,"Left/right selects   CLEAR back",19,209);
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return;
        if(key==LEFT)saveSlot=(saveSlot+2)%3;
        if(key==RIGHT)saveSlot=(saveSlot+1)%3;
        if(key==3&&new_seed())return;
        if(key==1){
            if(saveBytes&&!confirm("Save to this slot?","The last good copy is kept."))continue;
            int status=save_game();
            if(status==SAVE_OK||status==SAVE_RAM){
                panel();label(4,status==SAVE_OK?"Saved in Archive":"Archive full - saved in RAM",23,95);
                label(5,"Slot ",23,122);gfx_PrintUInt(saveSlot+1,1);gfx_PrintString("   /   ");
                gfx_PrintUInt(saveBytes,1);gfx_PrintString(" bytes");
                label(5,"ENTER returns to game",23,185);gfx_SwapDraw();input();return;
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
