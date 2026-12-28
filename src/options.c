#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "options.h"
#include "ui.h"
int opt_fov_deg=84,opt_render_distance=14,opt_sky=2;
void init_options(void){}
static const char *labels[]={"View angle","Distance","Sky tone"};
static int *settings[]={&opt_fov_deg,&opt_render_distance,&opt_sky};
static const int low[]={60,2,1},high[]={120,14,10};
void options_menu(void){
    int sel=0;
    while(kb_IsDown(kb_KeyVars))kb_Scan();
    for(;;){
        panel("Display");
        for(int i=0;i<3;i++){
            int y=45+39*i,v=*settings[i];
            int pos=(v-low[i])*114/(high[i]-low[i]);
            button(23,y,274,34,i==sel);
            text_at(INK,33,y+13,labels[i]);
            box(INK,126,y+14,124,6);
            if(pos)box(FOREST,128,y+15,pos,4);
            bevel(126+pos,y+8,10,18,i==sel?GOLD:PAPER,CREAM,UMBER);
            text_at(INK,258,y+13,"");gfx_PrintUInt(v,1);
        }
        static const char *const tips[]={
            "Higher values widen the view",
            "Shorter distances can run faster",
            "Adjust the brightness of the sky"
        };
        center(UMBER,160,172,tips[sel]);
        hint(0,0,"Up/Down","Select");
        hint(1,0,"< >","Adjust");
        hint(0,1,"VARS","Back");
        text_at(PAPER,166,224,"MCCE   Preview");
        gfx_SwapDraw();
        delay(100);
        kb_Scan();
        if(kb_IsDown(kb_KeyVars)||kb_IsDown(kb_KeyClear))break;
        if(kb_IsDown(kb_KeyUp))sel=(sel+2)%3;
        if(kb_IsDown(kb_KeyDown))sel=(sel+1)%3;
        int dir=(!!kb_IsDown(kb_KeyRight))-(!!kb_IsDown(kb_KeyLeft));
        int v=*settings[sel]+dir;
        if(v>=low[sel]&&v<=high[sel])*settings[sel]=v;
    }
    while(kb_IsDown(kb_KeyVars)||kb_IsDown(kb_KeyClear))kb_Scan();
}
