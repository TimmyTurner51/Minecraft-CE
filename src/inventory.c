#include "inventory.h"
#include "texture.h"
#include <graphx.h>
#include <string.h>
#include <keypadc.h>
#include <sys/timers.h>
stack_t pack[PACK];
int hotbarVals[10], hotbarSlot;
void init_inventory(void){}
void init_hotbar(void){
    memset(pack,0,sizeof pack);
    for(int i=0;i<5;i++){hotbarVals[i]=i+1;hotbarVals[i+5]=64;}
}
static void rect(int c,int x,int y,int w,int h){
    gfx_SetColor(c);gfx_FillRectangle_NoClip(x,y,w,h);
}
static stack_t get(int i){
    if(i<PACK)return pack[i];
    return (stack_t){hotbarVals[i-PACK],hotbarVals[i-PACK+5]};
}
static void put(int i,stack_t a){
    if(i<PACK)pack[i]=a;
    else{hotbarVals[i-PACK]=a.id;hotbarVals[i-PACK+5]=a.count;}
}
int room_for(int id){
    int freeSlot=-1;
    // Scan the quick slots first, filling existing stacks before empty ones.
    for(int j=0;j<SLOTS;j++){
        int i=(j+PACK)%SLOTS;
        stack_t a=get(i);
        if(a.id==id && a.count<64)return i;
        if(!a.id && freeSlot<0)freeSlot=i;
    }
    return freeSlot;
}
void collect(int slot,int id){
    put(slot,(stack_t){id,get(slot).count+1});
}
void transfer(int src,int dst){
    if(src==dst)return;
    stack_t a=get(src),b=get(dst);
    if(a.id && a.id==b.id && b.count<64){
        int n=64-b.count;
        if(n>a.count)n=a.count;
        b.count+=n;a.count-=n;
        if(!a.count)a.id=0;
    }else{stack_t temp=a;a=b;b=temp;}
    put(src,a);put(dst,b);
}
static void draw_slot(int i,int x,int y,int border){
    stack_t a=get(i);
    rect(border,x,y,27,28);
    rect(2,x+2,y+2,23,24);
    if(!a.id)return;
    uint8_t *dst=(uint8_t*)gfx_vbuffer+(y+4)*320+x+5;
    const uint8_t *tile=faceTiles[a.id][4];
    for(int row=0;row<16;row++){
        memcpy(dst,tile,16);dst+=320;tile+=16;
    }
    int at=x+(a.count<10?17:9);
    gfx_SetTextFGColor(0);gfx_SetTextXY(at+1,y+19);gfx_PrintUInt(a.count,1);
    gfx_SetTextFGColor(255);gfx_SetTextXY(at,y+18);gfx_PrintUInt(a.count,1);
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
    for(int i=0;i<5;i++)
        draw_slot(PACK+i,90+i*28,209,hotbarSlot==i?4:3);
}

void inventory_menu(void){
    static const char *const names[]={"Empty","Grass","Dirt","Log","Leaves","Planks","Stone"};
    int cur=0,src=-1;
    for(;;){
        while(kb_AnyKey())delay(5);
        gfx_FillScreen(0);
        gfx_SetTextFGColor(4);
        gfx_PrintStringXY("BACKPACK",26,12);
        gfx_PrintStringXY("HOTBAR",26,133);
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY(names[get(cur).id],217,12);
        for(int i=0;i<SLOTS;i++){
            int x=i<PACK?26+(i%9)*30:26+(i-PACK)*30;
            int y=i<PACK?31+(i/9)*31:147;
            draw_slot(i,x,y,i==cur?4:i==src?5:3);
        }
        gfx_SetTextFGColor(4);
        gfx_PrintStringXY(src<0?"ENTER  Pick stack":"ENTER  Move, merge or swap",26,188);
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY("Y= to GRAPH  Send to hotbar",26,203);
        gfx_PrintStringXY("1 or CLEAR   Back",26,218);
        gfx_SwapDraw();
        while(!kb_AnyKey())delay(5);
        if(kb_IsDown(kb_KeyClear)||kb_IsDown(kb_Key1))break;
        if(kb_IsDown(kb_KeyUp) && cur>=9)cur-=9;
        else if(kb_IsDown(kb_KeyDown) && cur<PACK)cur=cur>=23?SLOTS-1:cur+9;
        else if(kb_IsDown(kb_KeyLeft) && cur)cur--;
        else if(kb_IsDown(kb_KeyRight) && cur<SLOTS-1)cur++;
        if(kb_IsDown(kb_KeyEnter)){
            if(src>=0){transfer(src,cur);src=-1;}
            else if(get(cur).id)src=cur;
        }
        for(int i=0;i<5;i++)if(kb_Data[1]&(16>>i)){
            transfer(src>=0?src:cur,PACK+i);
            hotbarSlot=i;src=-1;break;
        }
    }
    while(kb_AnyKey())delay(5);
    invalidate_hotbar();
}
