#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "save.h"
#include "inventory.h"
#include "player.h"
#include "ui.h"
#include "render.h"
#include "options.h"

static const uint16_t digits[]={kb_Key0,kb_Key1,kb_Key2,kb_Key3,kb_Key4,kb_Key5,kb_Key6,kb_Key7,kb_Key8,kb_Key9};
enum { BACK=10,OK,LEFT,RIGHT,ERASE };
static int input(void){
    for(;;){
        ui_wait(false);
        if(ui_down(kb_KeyClear)||ui_down(kb_KeyPrgm))return BACK;
        if(ui_down(kb_KeyEnter))return OK;
        if(ui_down(kb_KeyDel))return ERASE;
        if(ui_down(kb_KeyLeft)||ui_down(kb_KeyUp))return LEFT;
        if(ui_down(kb_KeyRight)||ui_down(kb_KeyDown))return RIGHT;
        for(int j=0;j<10;j++)if(ui_down(digits[j]))return j;
    }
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
static bool new_seed(bool starting){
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
        center(UMBER,160,133,starting && !length?"Leave blank for seed 84":"Same seed, same terrain");
        button(65,152,190,28,starting||length>0);
        center(INK,160,162,"ENTER   Start world");
        hint(0,0,"0-9","Seed");
        hint(1,0,"DEL","Erase");
        hint(0,1,"CLEAR","Cancel");
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return false;
        if(key==ERASE&&length){value/=10;length--;}
        if(key<10&&length<6){value=value*10+key;length++;}
        if(key==OK&&(length||starting)){
            if(!length)value=84;
            if(!starting && !confirm("Start a new world?","Unsaved changes will be lost."))return false;
            world_new(value);init_hotbar();hotbarSlot=0;player_init(&pc);
            return true;
        }
    }
}
bool worlds_menu(void){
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
        center(PAPER,160,224,"4   Return to title");
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return false;
        if(key==4 && confirm("Return to title?","Unsaved changes will be lost."))return true;
        if(key==LEFT)saveSlot=(saveSlot+2)%3;
        if(key==RIGHT)saveSlot=(saveSlot+1)%3;
        if(key==3&&new_seed(false))return false;
        if(key==1){
            if(saveBytes&&!confirm("Replace this save?","The last good copy is kept."))continue;
            int status=save_game();
            if(status==SAVE_OK||status==SAVE_RAM){
                dialog(status==SAVE_OK?"Saved in Archive":"Saved in RAM",
                    status==SAVE_OK?"World saved successfully":"RAM resets erase this save.");
                text_at(INK,90,141,"Slot ");gfx_PrintUInt(saveSlot+1,1);
                gfx_PrintString("   ");gfx_PrintUInt(saveBytes,1);gfx_PrintString(" bytes");
                hint(0,0,"ENTER","Return");
                gfx_SwapDraw();input();return false;
            }
            message(status==SAVE_CONFLICT?"Name in use. Try another slot.":"Save failed. Check free space.");
        }
        if(key==2){
            if(!saveBytes){message("No valid save in this slot.");continue;}
            if(!confirm("Load this slot?","Unsaved changes will be lost."))continue;
            if(load_game())return false;
            message("Could not load this save.");
        }
    }
}

static bool choose_save(void){
    // Scan each slot once on entry. Moving the selector never opens a file.
    unsigned seeds[3];int sizes[3];
    int sel=saveSlot;
    for(int i=0;i<3;i++){
        saveSlot=i;scan_slot();
        seeds[i]=saveSeed;sizes[i]=saveBytes;
    }
    saveSlot=sel;
    for(;;){
        panel("Load world");
        for(int i=0;i<3;i++){
            int y=47+41*i;
            button(24,y,272,35,sel==i);
            text_at(INK,34,y+14,"Slot ");gfx_PrintUInt(i+1,1);
            if(sizes[i]){
                text_at(INK,106,y+14,"Seed ");gfx_PrintUInt(seeds[i],1);
                text_at(INK,211,y+14,"");gfx_PrintUInt(sizes[i],1);gfx_PrintString(" B");
            }else text_at(UMBER,106,y+14,"Empty");
        }
        center(UMBER,160,175,sizes[sel]?"Press ENTER to play":"No world saved here");
        hint(0,0,"Arrows","Select");hint(1,0,"ENTER","Load");
        hint(0,1,"CLEAR","Back");
        gfx_SwapDraw();
        int key=input();
        if(key==BACK)return false;
        if(key==LEFT)sel=(sel+2)%3;
        if(key==RIGHT)sel=(sel+1)%3;
        if(key>=1&&key<=3)sel=key-1;
        if(key==OK && sizes[sel]){
            saveSlot=sel;
            if(load_game())return true;
            message("Could not load this save.");
        }
    }
}
// Original turf-capped limestone lettering. Each bit is one 6-pixel block.
// Draw a continuous dark silhouette and depth before the stone faces.
static void logo(void){
    static const uint8_t glyphs[4][7]={
        {0x63,0x77,0x7f,0x6b,0x63,0x63,0x63},
        {0x3f,0x7f,0x60,0x60,0x60,0x7f,0x3f},
        {0x3f,0x7f,0x60,0x60,0x60,0x7f,0x3f},
        {0x7f,0x7f,0x60,0x7c,0x60,0x7f,0x7f}
    };
    for(int pass=0;pass<3;pass++)for(int g=0;g<4;g++)for(int j=0;j<7;j++){
        for(int i=0;i<7;i++)if(glyphs[g][j]&(64>>i)){
            int x=58+53*g+6*i,y=18+6*j;
            if(pass==0)box(INK,x-2,y-2,12,16);
            else if(pass==1)box(UMBER,x+2,y+6,6,6);
            else{
                bool cap=!j;
                int color=cap?MOSS:(i+3*j+g)%5?PAPER:STONE;
                box(color,x,y,6,6);
                if(!j || !(glyphs[g][j-1]&(64>>i)))box(cap?LIME:CREAM,x,y,6,1);
                if(j && !(glyphs[g][j+1<7?j+1:j]&(64>>i)))box(RIM,x,y+5,6,1);
                if(cap)box(FOREST,x,y+5,6,1);
                else if((i+j+g)%3==0)box(RIM,x+2,y+2,2,2);
            }
        }
    }
}
bool title_menu(void){
    static const char *const labels[]={"New world","Load world","Settings","Quit"};
    static const uint16_t shortcuts[]={kb_Key1,kb_Key2,kb_Key3,kb_Key4};
    int sel=0;
    bool fresh=true;
    player_t camera={1920,11008,352,354,6};
    for(;;){
        if(fresh){
            // The title uses a separate camera, never the player's saved pose.
            render_scene(&camera,&world,2,false);
            logo();
            box(INK,37,215,246,17);
            center(CREAM,160,220,"Up / Down    ENTER to choose");
            fresh=false;
        }else gfx_BlitScreen();
        for(int i=0;i<4;i++){
            int y=85+30*i;
            button(24,y,155,27,i==sel);
            box(i==sel?FOREST:UMBER,31,y+5,17,17);
            text_at(WHITE,36,y+10,"");gfx_PrintUInt(i+1,1);
            text_at(INK,58,y+10,labels[i]);
            if(i==sel)text_at(INK,161,y+10,">");
        }
        gfx_SwapDraw();
        ui_wait(false);
        if(ui_down(kb_KeyClear))return false;
        if(ui_down(kb_KeyUp))sel=(sel+3)%4;
        else if(ui_down(kb_KeyDown))sel=(sel+1)%4;
        else{
            int pick=ui_down(kb_KeyEnter)?sel:-1;
            for(int i=0;i<4;i++)if(ui_down(shortcuts[i]))pick=i;
            if(pick<0)continue;
            sel=pick;
            if(pick==3)return false;
            menuEdges=true;
            render_scene(&camera,&world,4,false);
            menuEdges=false;uiPrimed=true;
            if(pick==2)options_menu();
            if(pick==1 && choose_save())return true;
            if(pick==0 && new_seed(true))return true;
            fresh=true;
        }
    }
}
