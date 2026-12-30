#include "render.h"
#include "inventory.h"
#include "blocks.h"
#include "pigs.h"
#include <keypadc.h>
#define pressed(k) (keys[(k)>>8] & (k))

bool moving(void){
    return keys[7] || (keys[1]&kb_Del) || (keys[3]&kb_4) || (keys[1]&(kb_2nd|kb_Mode)) || (keys[2]&(kb_Math|kb_Alpha)) ||
           (keys[3]&kb_Apps) || (keys[4]&kb_Stat);
}

void player_init(player_t *p){
    *p=(player_t){7*256+128,EYE_Y*256+154,256+96,12,5};
}

bool packFull;
static bool finished;
static void edit(player_t *p,bool place,bool mine,int ticks){
    static const uint8_t hardness[]={0,18,16,32,10,26,44,32};
    packFull=false;
    if(!mine)finished=false;
    if(!mine||!hasBestFace)miningTicks=miningStage=0;
    if(!hasBestFace)return;
    int x=selectedBlockX,y=selectedBlockY,z=selectedBlockZ;
    if(mine){
        if(finished)return;
        int b=world_read(&world,x,y,z);
        if(!b||b>BLOCK_TABLE)return;
        int slot=room_for(b);
        if(slot<0){packFull=true;miningTicks=miningStage=0;return;}
        // Store work done, so switching tools only affects future ticks.
        miningTicks+=ticks*tool_speed(hotbarVals[hotbarSlot],b);
        if(miningTicks<hardness[b]){
            miningStage=1+miningTicks*8/hardness[b];
            return;
        }
        miningTicks=miningStage=0;
        finished=true;
        if(world_write(&world,x,y,z,0))collect(slot,b);
    }else if(place && hotbarVals[hotbarSlot+5] && hotbarVals[hotbarSlot]<=BLOCK_TABLE){
        int a=x+nox[selectedFace],b=y+noy[selectedFace],c=z+noz[selectedFace];
        if(world_read(&world,a,b,c) || player_inside(p,a,b,c))return;
        if(world_write(&world,a,b,c,hotbarVals[hotbarSlot]) && !--hotbarVals[hotbarSlot+5])
            hotbarVals[hotbarSlot]=0;
    }
}

extern int q10(int a,int b);
static uint8_t held;
void player_release(void){ held=0;finished=packFull=false;miningTicks=miningStage=0; }

void player_update(player_t *p,int ticks){
    // Edges for jumping, toggling and editing. No release wait can
    // suspend gravity in midair.
    uint8_t now=(pressed(kb_Key5)?1:0)|(pressed(kb_Key2nd)?2:0)|
                (pressed(kb_KeyGraphVar)?4:0)|(pressed(kb_KeyDel)?8:0)|
                (pressed(kb_Key3)?16:0)|(pressed(kb_Key4)?32:0);
    uint8_t down=now&~held;
    held=now;
    if(down&16)skip_time();
    if(now&32)strike(ticks);
    int turn=!!pressed(kb_KeyRight)-!!pressed(kb_KeyLeft);
    int tilt=!!pressed(kb_KeyUp)-!!pressed(kb_KeyDown);
    p->yaw+=turn*ticks*2;
    if(p->yaw>=360)p->yaw-=360;
    if(p->yaw<0)p->yaw+=360;
    p->pitch+=tilt*ticks*2;
    if(p->pitch>89)p->pitch=89;
    if(p->pitch< -89)p->pitch=-89;

    if(pressed(kb_KeyYequ))hotbarSlot=0;
    if(pressed(kb_KeyWindow))hotbarSlot=1;
    if(pressed(kb_KeyZoom))hotbarSlot=2;
    if(pressed(kb_KeyTrace))hotbarSlot=3;
    if(pressed(kb_KeyGraph))hotbarSlot=4;
    edit(p,down&4,now&8,ticks);

    int walk=!!pressed(kb_KeyMode)-!!pressed(kb_KeyApps);
    int strafe=!!pressed(kb_KeyStat)-!!pressed(kb_KeyAlpha);
    bool sneak=pressed(kb_KeySub);
    int speed=sneak?8:pressed(kb_KeyAdd)?32:20;
    int dx=0,dz=0;
    if(walk||strafe){
        if(walk&&strafe)speed=(speed*181+128)>>8;
        int sy=sine(p->yaw),cy=cosine(p->yaw);
        dx=q10(walk*sy+strafe*cy,speed);
        dz=q10(walk*cy-strafe*sy,speed);
    }
    int rise=(!!pressed(kb_Key2nd)-!!pressed(kb_KeyMath))*24;
    player_physics(p,dx,dz,rise,down&1,down&2,sneak,ticks);
}
