#ifndef TEXTURE_H
#define TEXTURE_H
#include <stdint.h>
extern uint8_t *faceTiles[9][6];
void init_tiles(void);
void highlight(int type,int vertical,int stage,int width);
#endif
