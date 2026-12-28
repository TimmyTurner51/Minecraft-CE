#include "inventory.h"
#include "texture.h"
#include "blocks.h"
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
        if(a.id==id && a.count<STACK_MAX(id))return i;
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
    if(a.id && a.id==b.id && b.count<STACK_MAX(a.id)){
        int n=STACK_MAX(a.id)-b.count;
        if(n>a.count)n=a.count;
        b.count+=n;a.count-=n;
        if(!a.count)a.id=0;
    }else{stack_t temp=a;a=b;b=temp;}
    put(src,a);put(dst,b);
}
static const char *const names[]={
    "Empty","Grass","Dirt","Log","Leaves","Planks","Stone","Crafting table",
    "Sticks","Wood pick","Wood axe","Wood shovel","Stone pick","Stone axe","Stone shovel"
};
int tool_speed(int tool,int block){
    int kind=block==BLOCK_STONE?WOOD_PICK:
        (block==BLOCK_PLANK||block==BLOCK_TABLE||block==BLOCK_TRUNK)?WOOD_AXE:
        (block==BLOCK_GRASS||block==BLOCK_DIRT)?WOOD_SPADE:0;
    if(!kind)return 1;
    return tool==kind?2:tool==kind+3?3:1;
}
// Tiny silhouettes share a diagonal handle, with separate wood and stone heads.
static void item_icon(int id,int x,int y){
    if(id>=ITEM_STICK){
        static const uint8_t shape[3][8]={
            {0x70,0x3c,0x1e,0x0e,0x06,0x02,0,0},
            {0x18,0x3c,0x7e,0x76,0x20,0,0,0},
            {0x07,0x0f,0x0f,0x0e,0,0,0,0}
        };
        for(int n=0;n<7;n++){
            rect(42,x+2*n,y+13-2*n,3,3);
            rect(49,x+2*n,y+13-2*n,2,2);
        }
        if(id==ITEM_STICK)return;
        const uint8_t *mask=shape[(id-WOOD_PICK)%3];
        for(int row=0;row<6;row++)for(int col=0;col<8;col++)if(mask[row]&(128>>col))
            rect((id>=STONE_PICK?62:47)+((row+col)&2),x+2*col,y+2*row,2,2);
        return;
    }
    uint8_t *dst=(uint8_t*)gfx_vbuffer+y*320+x;
    const uint8_t *tile=faceTiles[id][id==BLOCK_TABLE?0:4];
    for(int row=0;row<16;row++){
        memcpy(dst,tile,16);dst+=320;tile+=16;
    }
}
static void draw_slot(int i,int x,int y,int border){
    stack_t a=get(i);
    rect(border,x,y,27,28);
    rect(2,x+2,y+2,23,24);
    if(!a.id)return;
    item_icon(a.id,x+5,y+4);
    if(a.id>=WOOD_PICK)return;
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

    int cur=0,src=-1;
    for(;;){
        while(kb_AnyKey())delay(5);
        gfx_FillScreen(0);
        gfx_SetTextFGColor(4);
        gfx_PrintStringXY("BACKPACK",26,12);
        gfx_PrintStringXY("HOTBAR",26,133);
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY(names[get(cur).id],179,12);
        for(int i=0;i<SLOTS;i++){
            int x=i<PACK?26+(i%9)*30:26+(i-PACK)*30;
            int y=i<PACK?31+(i/9)*31:147;
            draw_slot(i,x,y,i==cur?4:i==src?5:3);
        }
        gfx_SetTextFGColor(4);
        gfx_PrintStringXY(src<0?"ENTER  Pick stack":"ENTER  Move, merge or swap",26,188);
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY("Y= to GRAPH  Send to hotbar",26,203);
        gfx_PrintStringXY("1 or CLEAR   Back     2 Craft",26,218);
        gfx_SwapDraw();
        while(!kb_AnyKey())delay(5);
        if(kb_IsDown(kb_KeyClear)||kb_IsDown(kb_Key1))break;
        if(kb_IsDown(kb_Key2)){craft_menu(false);src=-1;continue;}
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

// Bits 0..8 describe the recipe from top left to bottom right.
typedef struct {uint8_t output,amount,material;uint16_t cells;} recipe_t;
static const recipe_t recipes[]={
    {BLOCK_TABLE,1,BLOCK_PLANK,0x1b},
    {ITEM_STICK,4,BLOCK_PLANK,0x09},
    {BLOCK_PLANK,4,BLOCK_TRUNK,1},
    {WOOD_PICK,1,BLOCK_PLANK,7},
    {WOOD_AXE,1,BLOCK_PLANK,0x0b},
    {WOOD_SPADE,1,BLOCK_PLANK,2},
    {STONE_PICK,1,BLOCK_STONE,7},
    {STONE_AXE,1,BLOCK_STONE,0x0b},
    {STONE_SPADE,1,BLOCK_STONE,2}
};
enum {HAND=3,ALL=9,MADE=0,MISSING=1,FULL=2};
static int ingredient(const recipe_t *r,int cell){
    if(r->cells&(1<<cell))return r->material;
    return r->output>=WOOD_PICK && (cell==4||cell==7)?ITEM_STICK:0;
}
static int needed(const recipe_t *r){
    int n=0;
    for(int i=0;i<9;i++)if(r->cells&(1<<i))n++;
    return n;
}
static int owned(int id){
    int n=0;
    for(int i=0;i<SLOTS;i++){
        stack_t a=get(i);
        if(a.id==id)n+=a.count;
    }
    return n;
}
static bool spend(stack_t *items,int id,int n){
    for(int i=0;i<SLOTS && n;i++){
        if(items[i].id!=id)continue;
        int remove=items[i].count<n?items[i].count:n;
        items[i].count-=remove;n-=remove;
        if(!items[i].count)items[i].id=0;
    }
    return !n;
}
int craft(int recipe,bool bench,int equip){
    if((unsigned)recipe>=(bench?ALL:HAND) || equip< -1 || equip>=5)return MISSING;
    const recipe_t *r=recipes+recipe;
    // Stage the whole transaction on the stack. Consuming the last ingredient
    // can open the only available slot, or the result can span two stacks.
    stack_t items[SLOTS];
    for(int i=0;i<SLOTS;i++)items[i]=get(i);
    if(!spend(items,r->material,needed(r)) ||
       (r->output>=WOOD_PICK && !spend(items,ITEM_STICK,2)))return MISSING;
    int n=r->amount,dst=-1;
    for(int pass=0;pass<2;pass++)for(int i=0;i<SLOTS && n;i++){
        stack_t *a=items+i;
        if(a->id!=(pass?0:r->output))continue;
        int room=STACK_MAX(r->output)-a->count;
        if(!room)continue;
        if(room>n)room=n;
        a->id=r->output;a->count+=room;n-=room;dst=i;
    }
    if(n)return FULL;
    for(int i=0;i<SLOTS;i++)put(i,items[i]);
    if(equip>=0){
        transfer(dst,PACK+equip);
        hotbarSlot=equip;
    }
    return MADE;
}
static void text_at(int color,int x,int y,const char *s){
    gfx_SetTextFGColor(color);gfx_PrintStringXY(s,x,y);
}
static void amount(int id,int need,int y){
    int n=owned(id);
    item_icon(id,155,y);
    text_at(5,179,y+4,names[id]);
    gfx_SetTextFGColor(n<need?4:5);
    gfx_SetTextXY(245,y+4);gfx_PrintUInt(n,1);gfx_PrintString("/");gfx_PrintUInt(need,1);
}
void craft_menu(bool bench){
    int k=bench?HAND:0,total=bench?ALL:HAND,state=-1;
    for(;;){
        while(kb_AnyKey())delay(5);
        const recipe_t *r=recipes+k;
        gfx_FillScreen(0);
        rect(2,12,10,296,26);rect(4,12,10,4,26);
        text_at(4,23,19,bench?"CRAFTING TABLE":"HAND CRAFTING");
        text_at(5,244,19,"< ");gfx_PrintUInt(k+1,1);gfx_PrintString("/");gfx_PrintUInt(total,1);gfx_PrintString(" >");
        for(int i=0;i<9;i++){
            if(!bench && (i>=6||i%3==2))continue;
            int x=18+(i%3)*30+(bench?0:15),y=50+(i/3)*30+(bench?0:15);
            rect(3,x,y,28,28);rect(2,x+1,y+1,26,26);
            int id=ingredient(r,i);
            if(id)item_icon(id,x+6,y+6);
        }
        text_at(4,116,84,"->");
        rect(4,149,47,30,30);rect(2,151,49,26,26);
        item_icon(r->output,156,54);
        text_at(5,187,59,names[r->output]);
        if(r->amount>1)gfx_PrintString(" x4");
        text_at(5,237,78,"Have/Need");
        amount(r->material,needed(r),88);
        if(r->output>=WOOD_PICK)amount(ITEM_STICK,2,112);
        static const char *const tips[]={
            "Crafted!","Need more materials","Inventory full",
            "Aim at a placed table for tools",
            "Pick/rock   Axe/wood   Shovel/soil"
        };
        if(state==MADE && k==0)text_at(4,18,151,"Place table, aim at it and press 2");
        else text_at(4,18,151,tips[state>=0?state:!bench?3:4]);
        text_at(5,18,174,"Arrows  Recipe    ENTER  Craft");
        text_at(5,18,191,"Y= to GRAPH  Craft and equip");
        text_at(5,18,208,"2 or CLEAR   Back");
        gfx_SwapDraw();
        while(!kb_AnyKey())delay(5);
        if(kb_IsDown(kb_KeyClear)||kb_IsDown(kb_Key2))break;
        state=-1;
        if(kb_IsDown(kb_KeyLeft)||kb_IsDown(kb_KeyUp))k=k?k-1:total-1;
        else if(kb_IsDown(kb_KeyRight)||kb_IsDown(kb_KeyDown))k=k==total-1?0:k+1;
        else if(kb_IsDown(kb_KeyEnter))state=craft(k,bench,-1);
        else for(int i=0;i<5;i++)if(kb_Data[1]&(16>>i)){
            state=craft(k,bench,i);break;
        }
    }
    while(kb_AnyKey())delay(5);
    invalidate_hotbar();
}
