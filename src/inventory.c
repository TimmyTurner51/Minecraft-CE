#include "inventory.h"
#include "texture.h"
#include <graphx.h>
#include <string.h>
int hotbarVals[10], hotbarSlot;
void init_inventory(void){}
void init_hotbar(void){
    for(int i=0;i<5;i++){hotbarVals[i]=i+1;hotbarVals[i+5]=64;}
}
static void rect(int c,int x,int y,int w,int h){
    gfx_SetColor(c);gfx_FillRectangle_NoClip(x,y,w,h);
}
static int shown[10], selected=-1;
void invalidate_hotbar(void){ selected=-1; }
void render_hotbar(void){
    // The visible frame already contains a complete, opaque hotbar.
    if(selected==hotbarSlot && !memcmp(shown,hotbarVals,sizeof shown)){
        gfx_BlitRectangle(gfx_screen,88,207,144,32);
        return;
    }
    selected=hotbarSlot;
    memcpy(shown,hotbarVals,sizeof shown);
    rect(0,88,207,144,32);
    for(int i=0;i<5;i++){
        int x=90+i*28, b=hotbarVals[i];
        rect(hotbarSlot==i?4:3,x,209,27,28);
        rect(2,x+2,211,23,24);
        if(!b)continue;
        uint8_t *dst=(uint8_t*)gfx_vbuffer+213*320+x+5;
        const uint8_t *tile=faceTiles[b][4];
        for(int row=0;row<16;row++){
            memcpy(dst,tile,16);
            dst+=320; tile+=16;
        }
        int amount=hotbarVals[i+5], at=x+(amount<10?17:9);
        gfx_SetTextFGColor(0);gfx_SetTextXY(at+1,228);gfx_PrintUInt(amount,1);
        gfx_SetTextFGColor(255);gfx_SetTextXY(at,227);gfx_PrintUInt(amount,1);
    }
}
