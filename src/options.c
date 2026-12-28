#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "options.h"
int opt_fov_deg=84,opt_render_distance=14,opt_sky=2;
void init_options(void){}
static const char *labels[]={"FOV","Distance","Sky tone"};
static int *settings[]={&opt_fov_deg,&opt_render_distance,&opt_sky};
static const int low[]={60,2,1},high[]={120,14,10};
void options_menu(void){
    int sel=0;
    while(kb_IsDown(kb_KeyVars))kb_Scan();
    for(;;){
        gfx_FillScreen(0);
        gfx_SetTextFGColor(4); gfx_PrintStringXY("MCCE 0.10.0-dev.1   /   DISPLAY",34,27);
        for(int i=0;i<3;i++){
            int y=68+26*i;
            gfx_SetColor(i==sel?3:2);gfx_FillRectangle_NoClip(40,y,240,20);
            gfx_SetTextFGColor(i==sel?4:255);gfx_PrintStringXY(labels[i],53,y+6);
            gfx_SetTextXY(168,y+6);
            gfx_PrintUInt(*settings[i],1);
        }
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY("2nd jump/up   5 flight   MATH down",23,158);
        gfx_PrintStringXY("+ sprint     - sneak     9 home",23,175);
        gfx_PrintStringXY("Arrows adjust    VARS returns",23,192);
        gfx_PrintStringXY("ENTER cabin     6 valley turn",23,209);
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
