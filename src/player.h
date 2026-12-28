#ifndef MC_PLAYER_H
#define MC_PLAYER_H
#include "worldgen.h"
extern bool packFull;
extern bool flying,grounded;
void player_init(player_t *p);
bool player_arrive(player_t *p,bool fly,bool hoverIfAir);
bool player_inside(const player_t *p,int x,int y,int z);
void player_release(void);
void player_update(player_t *p,int ticks);
void player_physics(player_t *p,int dx,int dz,int rise,bool toggle,bool jump,bool guard,int ticks);
#endif
