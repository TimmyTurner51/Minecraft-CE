#include "ui.h"
#include <graphx.h>

void ui_init(void){
    static const uint16_t colors[]={
        gfx_RGBTo1555(224,219,200),gfx_RGBTo1555(255,251,230),
        gfx_RGBTo1555(146,135,119),gfx_RGBTo1555(70,62,55),
        gfx_RGBTo1555(104,98,88),gfx_RGBTo1555(168,164,147),
        gfx_RGBTo1555(46,98,57),gfx_RGBTo1555(119,173,74),
        gfx_RGBTo1555(177,218,100),gfx_RGBTo1555(146,51,42)
    };
    for(int i=0;i<10;i++)gfx_palette[PAPER+i]=colors[i];
    gfx_palette[152]=gfx_RGBTo1555(46,80,120);
    gfx_palette[153]=gfx_RGBTo1555(75,120,152);
    gfx_palette[154]=gfx_RGBTo1555(117,164,177);
    gfx_palette[155]=gfx_RGBTo1555(246,187,124);
    gfx_palette[156]=gfx_RGBTo1555(73,110,113);
    gfx_palette[157]=gfx_RGBTo1555(44,79,79);
    gfx_palette[158]=gfx_RGBTo1555(29,54,58);
    gfx_palette[159]=gfx_RGBTo1555(255,227,153);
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
static void pine(int x,int y,int c){
    box(c,x-1,y,3,43-y);
    for(int i=0;i<5;i++){
        int r=i*2+1;
        box(c,x-r,y+i*4,2*r+1,5);
    }
}
// A small skyline drawn directly into the back buffer. No bitmap kept in RAM.
void panel(const char *title){
    gfx_FillScreen(INK);
    for(int i=0;i<4;i++)box(152+i,0,i*10,320,10);
    box(159,268,11,20,20);box(CREAM,270,13,16,16);
    box(154,18,8,40,3);box(154,26,5,18,3);
    box(159,247,22,27,2);box(159,242,24,11,2);
    for(int x=0;x<320;x+=8){
        int y=23+((x/8*3)^(x/8))%12;
        box(156,x,y,8,44-y);
    }
    for(int i=0;i<4;i++){
        pine(10+i*15,12+(i*7)%11,157);
        pine(310-i*14,13+(i*5)%11,157);
    }
    pine(13,3,158);pine(36,16,158);pine(305,6,158);
    box(158,0,37,320,160);
    int x=160-(int)gfx_GetStringWidth(title);
    gfx_SetTextScale(2,2);
    text_at(INK,x+2,14,title);
    text_at(INK,x-1,11,title);text_at(INK,x+1,11,title);
    text_at(INK,x,10,title);text_at(CREAM,x,12,title);
    gfx_SetTextScale(1,1);
    box(INK,10,35,300,161);
    bevel(12,37,296,157,PAPER,CREAM,RIM);
}
