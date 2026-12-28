#include <fileioc.h>
#include <graphx.h>
#include <string.h>
#include "save.h"
#include "inventory.h"
#include "blocks.h"

// Fixed CE little-endian format. Bump magic for changes to generator or layout.
// Use the inactive LCD buffer as temporary space only while the menu owns it.
typedef struct __attribute__((packed)){
    char magic[4];
    uint16_t serial;
    unsigned seed;
    player_t pos;
    uint8_t counts[5],slot;
    uint16_t n,check;
} header_t;
_Static_assert(sizeof(header_t)==35 && sizeof(edit_t)==6,"CE save layout");
#define MAX_BYTES (sizeof(header_t)+6*EDIT_LIMIT+5+2*PACK)
#ifdef SAVE_TEST
static const char *names[3][2]={{"T4S1A","T4S1B"},{"T4S2A","T4S2B"},{"T4S3A","T4S3B"}};
#else
static const char *names[3][2]={{"MC4S1A","MC4S1B"},{"MC4S2A","MC4S2B"},{"MC4S3A","MC4S3B"}};
#endif
typedef struct { bool valid,other; uint16_t serial; } copy_t;
static copy_t copies[2];
int saveBytes;
unsigned saveSeed;
uint8_t saveSlot;
static uint16_t checksum(const uint8_t *data,int len){
    unsigned a=0,b=0;
    for(int i=0;i<len;i++){
        if(i==33||i==34)continue;
        a+=data[i]; if(a>=255)a-=255;
        b+=a; if(b>=255)b-=255;
    }
    return (b<<8)|a;
}
static int encode(uint8_t *data,uint16_t serial){
    header_t *h=(header_t*)data;
    memcpy(h->magic,"M4S1",4);
    h->serial=serial;h->seed=worldSeed;h->pos=pc;
    h->n=editCount;h->slot=hotbarSlot;
    for(int i=0;i<5;i++)h->counts[i]=hotbarVals[i+5];
    uint8_t *out=data+sizeof *h;
    bool extended=false;
    int x=0,y=0,z=0;
    for(int i=0;i<editCount;i++){
        edit_t *e=edits+i;
        if(e->id==BLOCK_TABLE)extended=true;
        int dx=e->x-x+8,dy=e->y-y+8,dz=e->z-z+8;
        if(i&&(unsigned)dx<16&&(unsigned)dy<16&&(unsigned)dz<16){
            *out++=128|(e->id<<4)|dx;
            *out++=(dy<<4)|dz;
        }else{
            *out++=e->id;*out++=e->y;
            memcpy(out,&e->x,4);out+=4;
        }
        x=e->x;y=e->y;z=e->z;
    }
    // Preserve compact M4S1 snapshots for the original fixed loadout.
    // M4S2 stores the five IDs and only occupied backpack slots.
    uint8_t *extra=out;
    bool changed=false;
    for(int i=0;i<5;i++){
        if(hotbarVals[i] && hotbarVals[i]!=i+1)changed=true;
        if(hotbarVals[i]>BLOCK_STONE)extended=true;
        *out++=hotbarVals[i];
    }
    for(int i=0;i<PACK;i++)if(pack[i].count){
        // M4S3 reuses the high count bit for the fourth item ID bit.
        int id=pack[i].id;
        if(id>BLOCK_STONE)extended=true;
        *out++=(i<<3)|(id&7);*out++=pack[i].count|((id&8)<<4);
        changed=true;
    }
    if(extended)h->magic[3]='3';
    else if(changed)h->magic[3]='2';
    else out=extra;
    int len=out-data;
    h->check=checksum(data,len);
    return len;
}
// Validation pass must finish before the old world is touched. Only repeat
// decoding for the selected snapshot, with a stable open AppVar pointer.
static bool known(const uint8_t *p){
    return !memcmp(p,"M4S",3)&&p[3]>='1'&&p[3]<='3';
}
static bool decode(const uint8_t *data,int len,bool commit){
    if(len<(int)sizeof(header_t)||len>(int)MAX_BYTES)return false;
    const header_t *h=(const header_t*)data;
    if(!known(data)||h->check!=checksum(data,len))return false;
    bool extended=h->magic[3]=='3';
    int maxItem=extended?ITEM_MAX:BLOCK_STONE;
    if(h->seed>999999||h->n>EDIT_LIMIT||h->slot>=5)return false;
    for(int i=0;i<5;i++)if(h->counts[i]>64)return false;
    player_t pos=h->pos;
    if(pos.x< -EDGE*256||pos.x>=EDGE*256||pos.z< -EDGE*256||pos.z>=EDGE*256||
       pos.y<16||pos.y>HEIGHT*256-17||pos.yaw<0||pos.yaw>=360||pos.pitch< -89||pos.pitch>89)return false;
    const uint8_t *p=data+sizeof *h,*end=data+len;
    int x=0,y=0,z=0;
    for(int i=0;i<h->n;i++){
        if(end-p<2)return false;
        int id=*p++,t=*p++;
        if(id&128){
            if(!i)return false;
            x+=(id&15)-8;y+=(t>>4)-8;z+=(t&15)-8;
            id=(id>>4)&7;
        }else{
            if(end-p<4)return false;
            int16_t a,b;
            memcpy(&a,p,2);memcpy(&b,p+2,2);p+=4;
            x=a;z=b;y=t;
        }
        if(x< -32768||x>32767||z< -32768||z>32767||(unsigned)y>=HEIGHT||id>(extended?BLOCK_TABLE:BLOCK_STONE))return false;
        if(commit)edits[i]=(edit_t){x,z,y,id};
    }
    const uint8_t *items=p;
    if(h->magic[3]!='1'){
        if(end-p<5)return false;
        for(int i=0;i<5;i++,p++)
            if(*p>maxItem || h->counts[i]>STACK_MAX(*p) || !!*p!=!!h->counts[i])return false;
        int prev=-1;
        while(p<end){
            if(end-p<2)return false;
            int index=p[0]>>3,id=(p[0]&7)|((p[1]&128)>>4),count=p[1]&127;
            p+=2;
            if(index<=prev||index>=PACK||!id||id>maxItem||!count||count>STACK_MAX(id))return false;
            prev=index;
        }
    }
    if(p!=end)return false;
    if(commit){
        world_new(h->seed);
        editCount=h->n;pc=pos;
        init_hotbar();hotbarSlot=h->slot;
        for(int i=0;i<5;i++){
            hotbarVals[i+5]=h->counts[i];
            hotbarVals[i]=!h->counts[i]?0:items==end?i+1:items[i];
        }
        if(items!=end){
            for(items+=5;items<end;items+=2)
                pack[items[0]>>3]=(stack_t){(items[0]&7)|((items[1]&128)>>4),items[1]&127};
        }
    }
    return true;
}
static int newest(void){
    int best=-1;
    saveBytes=0;saveSeed=0;
    for(int i=0;i<2;i++){
        copies[i]=(copy_t){0};
        uint8_t f=ti_Open(names[saveSlot][i],"r");
        if(!f)continue;
        int len=ti_GetSize(f);
        const uint8_t *p=ti_GetDataPtr(f);
        if(!p||len<4||!known(p))copies[i].other=true;
        else if(decode(p,len,false)){
            const header_t *h=(const header_t*)p;
            copies[i].valid=true;copies[i].serial=h->serial;
            if(best<0||(uint16_t)(h->serial-copies[best].serial)<32768){
                best=i;saveBytes=len;saveSeed=h->seed;
            }
        }
        ti_Close(f);
    }
    return best;
}
void scan_slot(void){newest();}
uint8_t save_game(void){
    int best=newest();
    int dest=best<0?copies[0].other:1-best;
    if(copies[dest].other)return SAVE_CONFLICT;
    gfx_Wait();
    uint8_t *buf=(uint8_t*)gfx_vbuffer;
    int len=encode(buf,best<0?1:copies[best].serial+1);
    uint8_t f=ti_Open(names[saveSlot][dest],"w+");
    if(!f)return SAVE_ERROR;
    bool ok=ti_Write(buf,1,len,f)==(size_t)len;
    if(ok){
        ti_Rewind(f);
        const void *data=ti_GetDataPtr(f);
        ok=data&&ti_GetSize(f)==len&&!memcmp(data,buf,len);
    }
    bool archived=ok&&ti_ArchiveHasRoom(len+64)&&ti_SetArchiveStatus(true,f);
    if(!ti_Close(f)||!ok)return SAVE_ERROR;
    if(newest()!=dest)return SAVE_ERROR;
    return archived?SAVE_OK:SAVE_RAM;
}
bool load_game(void){
    int best=newest();
    if(best<0)return false;
    uint8_t f=ti_Open(names[saveSlot][best],"r");
    if(!f)return false;
    const uint8_t *data=ti_GetDataPtr(f);
    bool ok=data&&decode(data,ti_GetSize(f),true);
    ti_Close(f);
    return ok;
}
