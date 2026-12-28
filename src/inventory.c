#include "inventory.h"
#include "texture.h"
#include "blocks.h"
#include "ui.h"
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
// Render an 18 x 20 isometric icon from the game's own three face textures.
// Work in screen columns so every pixel at the seams is covered exactly once.
static void cube(int id,int x,int y){
    static const uint8_t tex[]={0,1,3,5,7,9,11,13,15};
    static const uint8_t rows[]={0,1,3,4,6,7,9,10,12,13,15};
    uint8_t *base=(uint8_t*)gfx_vbuffer+y*320+x;
    const uint8_t *top=faceTiles[id][FACE_TOP];
    for(int u=0;u<18;u++){
        int col=u<9?u:17-u;
        int rise=col>>1;
        const uint8_t *side=faceTiles[id][u<9?FACE_FRONT:FACE_RIGHT];
        uint8_t *p=base+u+320*(4-rise);
        for(int v=0;v<=rise*2;v++){
            int a=(col>>1)+v-rise,b=(col>>1)-v+rise;
            a=tex[a];b=tex[b];
            *p=top[u<9?16*(15-b)+a:16*a+15-b];
            p+=320;
        }
        for(int v=0;v<11;v++){
            *p=side[16*rows[v]+(u<9?tex[col]:15-tex[col])];
            p+=320;
        }
    }
}
static void item_icon(int id,int x,int y){
    if(id>=ITEM_STICK){
        static const uint8_t shape[3][8]={
            {0x70,0x3c,0x1e,0x0e,0x06,0x02,0,0},
            {0x18,0x3c,0x7e,0x76,0x20,0,0,0},
            {0x07,0x0f,0x0f,0x0e,0,0,0,0}
        };
        for(int n=0;n<7;n++){
            box(42,x+2*n,y+13-2*n,3,3);
            box(49,x+2*n,y+13-2*n,2,2);
        }
        if(id==ITEM_STICK)return;
        const uint8_t *mask=shape[(id-WOOD_PICK)%3];
        for(int row=0;row<6;row++)for(int col=0;col<8;col++)if(mask[row]&(128>>col))
            box((id>=STONE_PICK?62:47)+((row+col)&2),x+2*col,y+2*row,2,2);
        return;
    }
    cube(id,x-1,y-2);
}
static void draw_slot(int i,int x,int y,int border){
    stack_t a=get(i);
    socket(x,y,27,border);
    if(!a.id)return;
    item_icon(a.id,x+5,y+5);
    if(a.id>=WOOD_PICK)return;
    int at=x+(a.count<10?16:8);
    gfx_SetTextFGColor(0);gfx_SetTextXY(at+1,y+17);gfx_PrintUInt(a.count,1);
    gfx_SetTextFGColor(255);gfx_SetTextXY(at,y+16);gfx_PrintUInt(a.count,1);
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
    box(0,88,207,144,32);
    for(int i=0;i<5;i++)
        draw_slot(PACK+i,90+i*28,209,hotbarSlot==i?1:0);
}

static void pack_slot(int i,int cur,int src){
    int border=i==cur?1:i==src?2:0;
    if(i<PACK)draw_slot(i,26+(i%9)*30,44+(i/9)*29,border);
    else draw_slot(i,26+(i-PACK)*30,150,border);
}
void inventory_menu(void){
    int cur=0,src=-1,old=-1;
    for(;;){
        int detail=src<0?cur:src;
        if(old<0){
            panel("Backpack");
            for(int i=0;i<SLOTS;i++)pack_slot(i,cur,src);
            text_at(UMBER,26,136,"Hotbar");
            box(FOREST,28+hotbarSlot*30,179,23,3);
            text_at(src<0?UMBER:FOREST,182,136,src<0?"Selected":"Moving");
            hint(0,0,"ENTER",src<0?"Pick up":"Move / swap");
            hint(1,0,"Y= to GRAPH","Equip");
            hint(0,1,"2","Craft");
            hint(1,1,"CLEAR","Back");
        }else{
            // Navigation only. The hidden page may contain an aborted frame.
            gfx_BlitScreen();
            pack_slot(old,cur,src);
            pack_slot(cur,cur,src);
        }
        if(old<0 || (src<0 && get(old).id!=get(cur).id)){
            bevel(180,150,118,31,2,INK,CREAM);
            center(WHITE,239,161,names[get(detail).id]);
        }
        gfx_SwapDraw();
        ui_wait(true);
        if(ui_down(kb_KeyClear)||ui_down(kb_Key1))break;
        old=cur;
        if(ui_down(kb_Key2)){craft_menu(false);src=old=-1;continue;}
        if(ui_down(kb_KeyUp) && cur>=9)cur-=9;
        else if(ui_down(kb_KeyDown) && cur<PACK)cur=cur>=23?SLOTS-1:cur+9;
        else if(ui_down(kb_KeyLeft) && cur)cur--;
        else if(ui_down(kb_KeyRight) && cur<SLOTS-1)cur++;
        if(ui_down(kb_KeyEnter)){
            old=-1;
            if(src>=0){transfer(src,cur);src=-1;}
            else if(get(cur).id)src=cur;
        }
        for(int i=0;i<5;i++)if(uiKeys[1]&(16>>i)){
            transfer(src>=0?src:cur,PACK+i);
            hotbarSlot=i;src=old=-1;break;
        }
    }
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
static void amount(int id,int need,int y){
    int n=owned(id);
    item_icon(id,143,y+2);
    text_at(UMBER,165,y+6,"");gfx_PrintUInt(need,1);gfx_PrintString(" ");
    gfx_PrintString(id==BLOCK_PLANK && need==1?"Plank":names[id]);
    gfx_SetTextFGColor(n<need?ERROR_RED:FOREST);
    gfx_SetTextXY(236,y+6);gfx_PrintUInt(n,1);gfx_PrintString(" held");
}
void craft_menu(bool bench){
    int k=bench?HAND:0,total=bench?ALL:HAND,state=-1;
    for(;;){
        const recipe_t *r=recipes+k;
        panel(bench?"Crafting table":"Hand crafting");
        // Recipe strip, with the selected output highlighted in gold.
        int left=bench?26:116;
        for(int i=0;i<total;i++){
            int x=left+i*30;
            socket(x,43,27,i==k);
            item_icon(recipes[i].output,x+5,48);
        }
        if(!bench){
            text_at(UMBER,93,53,"<");
            text_at(UMBER,216,53,">");
        }
        box(RIM,25,74,270,1);box(CREAM,25,75,270,1);
        for(int i=0;i<9;i++){
            if(!bench && (i>=6||i%3==2))continue;
            int x=25+(i%3)*26+(bench?0:13),y=83+(i/3)*26+(bench?0:13);
            socket(x,y,25,0);
            int id=ingredient(r,i);
            if(id)item_icon(id,x+5,y+4);
        }
        // Block arrow from the ingredient grid to the finished item.
        box(UMBER,108,118,18,6);
        for(int i=0;i<5;i++)box(UMBER,119+2*i,112+2*i,2,18-4*i);
        socket(136,83,32,2);item_icon(r->output,144,91);
        text_at(INK,176,94,names[r->output]);
        if(r->amount>1)gfx_PrintString(" x4");
        amount(r->material,needed(r),119);
        if(r->output>=WOOD_PICK)amount(ITEM_STICK,2,141);
        static const char *const tips[]={
            "Crafted!","Need more materials","Inventory full",
            "Aim at a table for tool recipes","For stone","For logs, planks and tables","For grass and dirt"
        };
        int tip=state>=0?state:r->output>=WOOD_PICK?4+(r->output-WOOD_PICK)%3:3;
        const char *note=state==MADE && k==0?"Place table, aim at it and press 2":
            bench && tip==3?"Use arrows to browse recipes":tips[tip];
        box(state==MADE?FOREST:state>0?ERROR_RED:2,22,166,276,19);
        center(WHITE,160,172,note);
        hint(0,0,"Arrows","Recipe");
        hint(1,0,"ENTER","Craft");
        hint(0,1,"Y= to GRAPH","Equip");
        hint(1,1,"CLEAR","Back");
        gfx_SwapDraw();
        ui_wait(false);
        if(ui_down(kb_KeyClear)||ui_down(kb_Key2))break;
        state=-1;
        if(ui_down(kb_KeyLeft)||ui_down(kb_KeyUp))k=k?k-1:total-1;
        else if(ui_down(kb_KeyRight)||ui_down(kb_KeyDown))k=k==total-1?0:k+1;
        else if(ui_down(kb_KeyEnter))state=craft(k,bench,-1);
        else for(int i=0;i<5;i++)if(uiKeys[1]&(16>>i)){
            state=craft(k,bench,i);break;
        }
    }
    invalidate_hotbar();
}
