#include "render.h"
#include "player.h"
#include "options.h"     // opt_fov_deg, opt_render_distance
#include "inventory.h"
#include <keypadc.h>    // for kb_Scan(), pressed(), and kb_KeyXXX
#define pressed(k) (keys[(k)>>8] & (k))
bool moving(void){
    return keys[7] || (keys[1]&(kb_2nd|kb_Mode)) || (keys[2]&(kb_Math|kb_Alpha)) ||
           (keys[3]&kb_Apps) || (keys[4]&kb_Stat);
}

void player_init(player_t *p) {
    p->x     = 7*256 + 128;
    p->y     = EYE_Y*256 + 154;
    p->z     = FP_ONE + 96;
    p->yaw   = 12;
    p->pitch = 5;
}

void player_update(player_t *p) {
    player_t old=*p;
    if(pressed(kb_KeyVars)){options_menu();return;}
    if (pressed(kb_KeyLeft))
        p->yaw = (p->yaw + 360 - ROT_STEP) % 360;
    if (pressed(kb_KeyRight))
        p->yaw = (p->yaw + ROT_STEP) % 360;
    if (pressed(kb_KeyUp) && p->pitch <= 89 - ROT_STEP)
        p->pitch += ROT_STEP;
    if (pressed(kb_KeyDown) && p->pitch >= -89 + ROT_STEP)
        p->pitch -= ROT_STEP;

    // precompute forward vector from yaw
    int idx  = ANG_IDX(p->yaw);
    int16_t sy = sin_table[idx], cy = cos_table[idx];
    int step=MOVE_STEP;

    // move forward/back along (sin,cos)
    if (pressed(kb_KeyMode)) {      // forward
        p->x += (sy * step) / TRIG_SCALE;
        p->z += (cy * step) / TRIG_SCALE;
    }
    if (pressed(kb_KeyApps)) {      // backward
        p->x -= (sy * step) / TRIG_SCALE;
        p->z -= (cy * step) / TRIG_SCALE;
    }

    // strafe right/left along (+cos,-sin)
    if (pressed(kb_KeyStat)) {      // strafe right
        p->x += ( cy * step) / TRIG_SCALE;
        p->z -= ( sy * step) / TRIG_SCALE;
    }
    if (pressed(kb_KeyAlpha)) {     // strafe left
        p->x -= ( cy * step) / TRIG_SCALE;
        p->z += ( sy * step) / TRIG_SCALE;
    }

    // vertical flight (unchanged)
    if (pressed(kb_Key2nd))  p->y += step;
    if (pressed(kb_KeyMath)) p->y -= step;

    // hotbar slot selection
    if (pressed(kb_KeyYequ)) hotbarSlot = 0;
    if (pressed(kb_KeyWindow)) hotbarSlot = 1;
    if (pressed(kb_KeyZoom)) hotbarSlot = 2;
    if (pressed(kb_KeyTrace)) hotbarSlot = 3;
    if (pressed(kb_KeyGraph)) hotbarSlot = 4;


    // Only the 16-bit world address range limits horizontal movement.
    if(p->y<16)p->y=16;
    if(p->y>HEIGHT*256-17)p->y=HEIGHT*256-17;
    if(p->x < -EDGE*256 || p->x>=EDGE*256 || p->z < -EDGE*256 || p->z>=EDGE*256 ||
       world_read(&world,p->x>>8,p->y>>8,p->z>>8)){
        p->x=old.x; p->y=old.y; p->z=old.z;
    }

    
    bool place=pressed(kb_KeyGraphVar), remove=pressed(kb_KeyDel);
    bool fire=hasBestFace;
    if(place||remove){while(kb_IsDown(kb_KeyGraphVar)||kb_IsDown(kb_KeyDel))kb_Scan();}
    if(!fire)return;
    int x=selectedBlockX, y=selectedBlockY, z=selectedBlockZ;
    if(remove){
        int b=world_read(&world,x,y,z);
        if(!b||b==255||!world_write(&world,x,y,z,0))return;
        for(int i=0;i<5;i++){
            if(hotbarVals[i]==b || !hotbarVals[i]){
                hotbarVals[i]=b;
                if(hotbarVals[i+5]<64)hotbarVals[i+5]++;
                break;
            }
        }
    }else if(place && hotbarVals[hotbarSlot+5]){
        int a=x+nox[selectedFace], b=y+noy[selectedFace], c=z+noz[selectedFace];
        if(world_read(&world,a,b,c))return;
        if(a==(p->x>>8) && b==(p->y>>8) && c==(p->z>>8))return;
        if(!world_write(&world,a,b,c,hotbarVals[hotbarSlot]))return;
        hotbarVals[hotbarSlot+5]--;
    }
}
