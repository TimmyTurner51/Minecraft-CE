#ifndef WORLDGEN_H
#define WORLDGEN_H
#include <stdint.h>
#include <stdbool.h>

// The renderer traverses a flat X,Z,Y window with one sentinel on each side.
#define HEIGHT 128
#define BASE_Y 32
#define EYE_Y (BASE_Y+10)
#define LAYERS 22
#define SIDE 29
#define PAD (SIDE+2)
#define STRIDE_Z (LAYERS+2)
#define STRIDE_X (PAD*STRIDE_Z)
#define EDGE 32768L
#define EDIT_LIMIT 512
typedef struct { int32_t x,y,z; int16_t yaw,pitch; } player_t;
typedef struct {
    int x0,z0,y0;
    bool ready;
    uint8_t cells[PAD*STRIDE_X];
    uint16_t bounds[PAD*PAD];
} world_t;
typedef struct { int16_t x,z; uint8_t y,id; } edit_t;
extern edit_t edits[EDIT_LIMIT];
extern unsigned worldSeed;
void relief_fill(uint8_t *map,int left,int front);
int world_surface(int x,int z);
void world_new(unsigned seed);
extern bool ceilingDirty;
extern world_t world;
extern player_t pc;
extern int editCount;
extern bool editFull;
void world_follow(world_t *w,int x,int y,int z);
uint8_t world_read(const world_t *w,int x,int y,int z);
bool world_write(world_t *w,int x,int y,int z,uint8_t id);
static inline int cell_index(const world_t *w,int x,int y,int z){
    return (x-w->x0+1)*STRIDE_X+(z-w->z0+1)*STRIDE_Z+(y-w->y0)+1;
}
#endif
