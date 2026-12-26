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
    p->y     = 10*256 + 154;
    p->z     = FP_ONE + 96;
    p->yaw   = 12;
    p->pitch = 5;
}

void world_set_block(chunk_t *chunk, int x, int y, int z, int face, uint8_t blockID) {
    // Adjust target block position if placing
    if (blockID != 0) {
        x += nox[face];
        y += noy[face];
        z += noz[face];
    }

    // Bounds check
    if (x < 0 || x >= CHUNK_SIZE ||
        y < 0 || y >= CHUNK_SIZE ||
        z < 0 || z >= CHUNK_SIZE) return;


    chunk->blocks[x][y][z] = blockID;
    world_mesh_dirty = true;
}

int world_get_block(chunk_t *chunk, int x, int y, int z, int *blockID, int *face) {
    (void)blockID;
    (void)face;
    // bounds check
    if (x < 0 || x >= CHUNK_SIZE ||
        y < 0 || y >= CHUNK_SIZE ||
        z < 0 || z >= CHUNK_SIZE) return 0;
    return chunk->blocks[x][y][z];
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


    // Keep the eye inside the padded grid and out of solid cells.
    if (p->x<16) p->x=16;
    if (p->y<16) p->y=16;
    if (p->z<16) p->z=16;
    if (p->x>4079) p->x=4079;
    if (p->y>4079) p->y=4079;
    if (p->z>4079) p->z=4079;
    if (world.blocks[p->x>>8][p->y>>8][p->z>>8]) {
        p->x=old.x; p->y=old.y; p->z=old.z;
    }

    
    bool place=pressed(kb_KeyGraphVar), remove=pressed(kb_KeyDel);
    bool fire=hasBestFace;
    if(place||remove){while(kb_IsDown(kb_KeyGraphVar)||kb_IsDown(kb_KeyDel))kb_Scan();}
    if(!fire)return;
    int x=selectedBlockX, y=selectedBlockY, z=selectedBlockZ;
    if(remove){
        int b=world.blocks[x][y][z];
        for(int i=0;i<5;i++){
            if(hotbarVals[i]==b || !hotbarVals[i]){
                hotbarVals[i]=b;
                if(hotbarVals[i+5]<64)hotbarVals[i+5]++;
                break;
            }
        }
        world_set_block(&world,x,y,z,selectedFace,0);
    }else if(place && hotbarVals[hotbarSlot+5]){
        int a=x+nox[selectedFace], b=y+noy[selectedFace], c=z+noz[selectedFace];
        if((unsigned)a>=16||(unsigned)b>=16||(unsigned)c>=16||world.blocks[a][b][c])return;
        if(a==(p->x>>8) && b==(p->y>>8) && c==(p->z>>8))return;
        world_set_block(&world,x,y,z,selectedFace,hotbarVals[hotbarSlot]);
        hotbarVals[hotbarSlot+5]--;
    }
}


