#ifndef MC_RENDER_H
#define MC_RENDER_H
#include <stdbool.h>
#include <stdint.h>
#include "worldgen.h"
#include "player.h"
#define TRIG_SCALE 1024
#define FP_ONE 256
#define ANG_IDX(a) (((a)+360)%360)
extern int16_t sin_table[360],cos_table[360];
extern const int8_t nox[6],noy[6],noz[6];
extern int selectedBlockX,selectedBlockY,selectedBlockZ,selectedFace;
extern bool hasBestFace, world_mesh_dirty;
extern uint8_t keys[8];
bool sample_keys(void);
bool clear_pending(void);
bool moving(void);
void init_trig_tables(void);
bool render_scene(const player_t *p,chunk_t *w,uint8_t scale,bool refine);
#endif
