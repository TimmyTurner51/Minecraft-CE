#include "ui.h"
#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include <time.h>

void ui_init(void){
    static const uint16_t colors[]={
        gfx_RGBTo1555(224,219,200),gfx_RGBTo1555(255,251,230),
        gfx_RGBTo1555(146,135,119),gfx_RGBTo1555(70,62,55),
        gfx_RGBTo1555(104,98,88),gfx_RGBTo1555(168,164,147),
        gfx_RGBTo1555(46,98,57),gfx_RGBTo1555(119,173,74),
        gfx_RGBTo1555(177,218,100),gfx_RGBTo1555(146,51,42)
    };
    for(int i=0;i<10;i++)gfx_palette[PAPER+i]=colors[i];
}
void box(int c,int x,int y,int w,int h){
    gfx_SetColor(c);gfx_FillRectangle_NoClip(x,y,w,h);
}
void text_at(int c,int x,int y,const char *s){
    gfx_SetTextFGColor(c);gfx_PrintStringXY(s,x,y);
}
void center(int c,int mid,int y,const char *s){
    text_at(c,mid-(int)gfx_GetStringWidth(s)/2,y,s);
}
void bevel(int x,int y,int w,int h,int fill,int top,int edge){
    box(edge,x,y,w,h);
    box(top,x,y,w-2,h-2);
    box(fill,x+2,y+2,w-4,h-4);
}
void socket(int x,int y,int size,int state){
    if(state){
        box(INK,x,y,size,size);
        box(state==1?GOLD:LIME,x+1,y+1,size-2,size-2);
        box(state==1?2:FOREST,x+3,y+3,size-6,size-6);
    }else bevel(x,y,size,size,WELL,UMBER,CREAM);
}
void button(int x,int y,int w,int h,bool active){
    box(INK,x,y,w,h);
    if(active)bevel(x+1,y+1,w-2,h-2,MOSS,LIME,FOREST);
    else bevel(x+1,y+1,w-2,h-2,STONE,PAPER,UMBER);
}
void hint(int col,int row,const char *key,const char *action){
    int x=col?166:12,y=201+row*19,w=gfx_GetStringWidth(key)+10;
    bevel(x,y,w,16,PAPER,CREAM,RIM);
    text_at(INK,x+5,y+4,key);
    text_at(WHITE,x+w+5,y+4,action);
}

// Menu edges are latched during background rays. A quick tap survives a
// redraw, but holding ENTER through a screen change cannot confirm again.
uint8_t uiKeys[8];
static uint8_t previous[8],pending[8];
static bool ready;
bool uiActive,liveMenus,uiPrimed;
void (*uiStep)(int mode);
static const char *heading;
#ifdef MENU_PROFILE
// CEmu autotester reads frame count, cursor samples, total frame time,
// total time from captured navigation edge through next menu swap, and max.
volatile uint32_t menuProfile[5];
static uint32_t detected;
#endif
static void ribbon(void){
    int x=160-(int)gfx_GetStringWidth(heading);
    // Outline the title directly against the world during play.
    if(!uiStep){box(INK,42,4,236,28);box(2,44,6,232,24);}
    gfx_SetTextScale(2,2);
    text_at(INK,x+2,14,heading);
    text_at(INK,x-1,11,heading);text_at(INK,x+1,11,heading);
    text_at(INK,x,10,heading);text_at(INK,x,12,heading);
    text_at(CREAM,x,11,heading);
    gfx_SetTextScale(1,1);
}
bool ui_poll(void){
    for(int i=1;i<8;i++){
        uint8_t b=kb_Data[i];
        if(i==1)b&=~kb_Mode;
        if(i==2)b&=~kb_Alpha;
        if(i==3)b&=~kb_Apps;
        if(i==4)b&=~kb_Stat;
        pending[i]|=b&~previous[i];
        previous[i]=b;
        if(pending[i])ready=true;
    }
#ifdef MENU_PROFILE
    if(uiStep && pending[7] && !detected)detected=clock();
#endif
    return ready;
}
void ui_begin(void){
    heading=NULL;uiPrimed=false;
    uiActive=true;
    kb_Scan();
    for(int i=1;i<8;i++){
        previous[i]=kb_Data[i];
        pending[i]=0;
    }
    ready=false;
}
void ui_end(void){
    uiActive=false;
    uiStep=NULL;
    // Do not hold the game hostage to a movement key on backpack close.
    do{
        kb_Scan();
        if(!(kb_Data[1]&~kb_Mode) && !(kb_Data[2]&~kb_Alpha) &&
           !(kb_Data[3]&~kb_Apps) && !(kb_Data[4]&~kb_Stat) &&
           !kb_Data[5] && !kb_Data[6] && !kb_Data[7])break;
        delay(4);
    }while(true);
}
static void wait_input(bool walk,bool repeat){
    uint32_t heldSince=clock();
#ifdef MENU_PROFILE
    if(detected){
        uint32_t t=clock()-detected;
        menuProfile[1]++;menuProfile[3]+=t;
        if(t>menuProfile[4])menuProfile[4]=t;
        detected=0;
    }
#endif
    bool active=liveMenus && uiStep;
    if(active)gfx_BlitScreen(); // Prime the second LCD page with the new controls.
    for(;;){
        kb_Scan();
        if(ui_poll())break;
        if(repeat && (kb_Data[7]&(kb_Left|kb_Right)) && clock()-heldSince>=6500){
            pending[7]=kb_Data[7]&(kb_Left|kb_Right);
            break;
        }
        if(!active){delay(4);continue;}
#ifdef MENU_PROFILE
        uint32_t start=clock();
#endif
        uiStep(walk?UI_WALK:UI_GRAVITY);
        if(ready)break;
        ribbon();
        gfx_SwapDraw();
#ifdef MENU_PROFILE
        menuProfile[0]++;menuProfile[2]+=clock()-start;
#endif
    }
    for(int i=1;i<8;i++){
        uiKeys[i]=pending[i];
        pending[i]=0;
    }
    ready=false;
}
void ui_wait(bool walk){wait_input(walk,false);}
void ui_adjust(void){wait_input(false,true);}
void panel(const char *title){
    if(uiStep && heading && heading!=title && !uiPrimed){
        uiStep(UI_STILL);
        uiPrimed=true;
    }
    heading=title;
    // Copy the last complete scene, including after save_game used the
    // hidden page as scratch memory. Every panel covers the same footprint.
    if(!uiPrimed)gfx_BlitScreen();
    uiPrimed=false;
    ribbon();
    box(INK,8,36,304,204);
    bevel(12,38,296,156,PAPER,CREAM,RIM);
}
