#ifndef MC_RENDER_H
#define MC_RENDER_H
#include <stdbool.h>
#include <stdint.h>
#include "worldgen.h"
#include "player.h"
#define TRIG_SCALE 1024
#define FP_ONE 256
#define ANG_IDX(a) (((a)+360)%360)
int sine(int angle);
int cosine(int angle);
extern const int8_t nox[6],noy[6],noz[6];
extern int selectedBlockX,selectedBlockY,selectedBlockZ,selectedFace;
extern bool hasBestFace,opaqueBar,backdrop,menuEdges;
extern uint8_t miningTicks, miningStage;
extern uint8_t keys[8];
bool sample_keys(void);
void start_scan(void);
bool poll_scan(void);
bool clear_pending(void);
bool moving(void);
void init_trig_tables(void);
bool render_scene(const player_t *p,world_t *w,uint8_t scale,bool refine);
#endif
