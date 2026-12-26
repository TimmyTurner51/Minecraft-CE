#ifndef _PLAYER_H_
#define _PLAYER_H_

#include "worldgen.h"  // now includes player_t and world_t

#define FP_SHIFT    8
#define ROT_STEP    5
#define MOVE_STEP   48
#define TAN_HALF_FOV  (1 << FP_SHIFT)

void player_init(player_t *p);
void player_update(player_t *p);

#endif // _PLAYER_H_
