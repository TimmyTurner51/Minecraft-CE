#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "options.h"
int opt_fov_deg=84,opt_render_distance=14,opt_sky=2;
#ifndef DEFAULT_RENDER_RESOLUTION
#define DEFAULT_RENDER_RESOLUTION 0
#endif
int opt_render_resolution=DEFAULT_RENDER_RESOLUTION;
int opt_motion=8;
void init_options(void){}
static const char *labels[]={"View","Motion","FOV","Distance","Sky tone"};
static const char *quality[]={"Adaptive","40 x 30","64 x 48","80 x 60","160 x 120","320 x 240"};
static int *settings[]={&opt_render_resolution,&opt_motion,&opt_fov_deg,&opt_render_distance,&opt_sky};
static const int low[]={0,4,60,2,1},high[]={5,8,120,14,10};
void options_menu(void){
    int sel=0;
    while(kb_IsDown(kb_KeyVars))kb_Scan();
    for(;;){
        gfx_FillScreen(0);
        gfx_SetTextFGColor(4); gfx_PrintStringXY("MCRAY   /   DISPLAY",53,28);
        for(int i=0;i<5;i++){
            int y=51+24*i;
            gfx_SetColor(i==sel?3:2);gfx_FillRectangle_NoClip(40,y,240,20);
            gfx_SetTextFGColor(i==sel?4:255);gfx_PrintStringXY(labels[i],53,y+6);
            gfx_SetTextXY(168,y+6);
            if(!i)gfx_PrintString(quality[opt_render_resolution]);
            else if(i==1)gfx_PrintString(quality[opt_motion==8?1:opt_motion==5?2:3]);
            else gfx_PrintUInt(*settings[i],1);
        }
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY("Arrows adjust    VARS returns",43,182);
        gfx_PrintStringXY("Adaptive sharpens to 160 x 120",43,200);
        gfx_SwapDraw();
        delay(100);
        kb_Scan();
        if(kb_IsDown(kb_KeyVars)||kb_IsDown(kb_KeyClear))break;
        if(kb_IsDown(kb_KeyUp))sel=(sel+4)%5;
        if(kb_IsDown(kb_KeyDown))sel=(sel+1)%5;
        int dir=(!!kb_IsDown(kb_KeyRight))-(!!kb_IsDown(kb_KeyLeft));
        int v=*settings[sel]+dir;
        if(sel==1 && dir)v=dir>0?(opt_motion==8?5:4):(opt_motion==4?5:8);
        if(v>=low[sel]&&v<=high[sel])*settings[sel]=v;
    }
    while(kb_IsDown(kb_KeyVars)||kb_IsDown(kb_KeyClear))kb_Scan();
}

