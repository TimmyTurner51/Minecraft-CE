#ifndef WORLDGEN_H
#define WORLDGEN_H
#include <stdint.h>
#include <stdbool.h>

// The renderer traverses a flat X,Z,Y window with one sentinel on each side.
#define HEIGHT 16
#define SIDE 34
#define PAD (SIDE+2)
#define STRIDE_Z (HEIGHT+2)
#define STRIDE_X (PAD*STRIDE_Z)
#define EDGE 32768L
#define EDIT_LIMIT 512
typedef struct { int32_t x,y,z; int16_t yaw,pitch; } player_t;
typedef struct {
    int x0,z0;
    bool ready;
    uint8_t cells[PAD*STRIDE_X];
} world_t;
extern world_t world;
extern player_t pc;
extern int editCount;
extern bool editFull;
void world_follow(world_t *w,int x,int z);
uint8_t world_read(const world_t *w,int x,int y,int z);
bool world_write(world_t *w,int x,int y,int z,uint8_t id);
static inline int cell_index(const world_t *w,int x,int y,int z){
    return (x-w->x0+1)*STRIDE_X+(z-w->z0+1)*STRIDE_Z+y+1;
}
#endif
