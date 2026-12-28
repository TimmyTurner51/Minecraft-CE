#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "options.h"
#include "ui.h"
#include "pigs.h"
int opt_fov_deg=84,opt_render_distance=14,opt_sky=2;
void init_options(void){}
static const char *labels[]={"View angle","Distance","Sky tone"};
static int *settings[]={&opt_fov_deg,&opt_render_distance,&opt_sky};
static const int low[]={60,2,1},high[]={120,14,10};
void options_menu(void){
    int sel=0;
    for(;;){
        panel("Settings");
        for(int i=0;i<4;i++){
            int y=44+30*i;
            button(23,y,274,27,i==sel);
            if(i==3){
                text_at(INK,33,y+10,"Menu background");
                text_at(INK,195,y+10,liveMenus?"< Live >":"< Paused >");
                continue;
            }
            int v=*settings[i],pos=(v-low[i])*114/(high[i]-low[i]);
            text_at(INK,33,y+10,labels[i]);
            box(INK,126,y+11,124,6);
            if(pos)box(FOREST,128,y+12,pos,4);
            bevel(126+pos,y+5,10,18,i==sel?GOLD:PAPER,CREAM,UMBER);
            text_at(INK,258,y+10,"");gfx_PrintUInt(v,1);
        }
        static const char *const tips[]={
            "Higher values widen the view",
            "Shorter distances can run faster",
            "Adjust the brightness of the sky",
            "Freeze the world in menus",
            "Walk with MODE/APPS in backpack"
        };
        center(UMBER,160,173,tips[sel+(sel==3 && liveMenus)]);
        hint(0,0,"Up/Down","Select");
        hint(1,0,"< >","Adjust");
        hint(0,1,"CLEAR","Back");
        hint(1,1,"3",pigCount==3?"Mobs   3":pigCount?"Mobs   1":"Mobs   Off");
        gfx_SwapDraw();
        if(sel==3)ui_wait(false);
        else ui_adjust();
        if(ui_down(kb_KeyVars)||ui_down(kb_KeyClear))break;
        if(ui_down(kb_Key3))pigCount=pigCount==3?0:pigCount?3:1;
        if(ui_down(kb_KeyUp))sel=(sel+3)%4;
        if(ui_down(kb_KeyDown))sel=(sel+1)%4;
        int dir=!!ui_down(kb_KeyRight)-!!ui_down(kb_KeyLeft);
        if(sel==3){
            if(dir || ui_down(kb_KeyEnter)){liveMenus=!liveMenus;sun_resume();}
        }else{
            int v=*settings[sel]+dir;
            if(v>=low[sel]&&v<=high[sel])*settings[sel]=v;
        }
    }
}
