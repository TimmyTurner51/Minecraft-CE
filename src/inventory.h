#ifndef INVENTORY_H
#define INVENTORY_H

#include <stdint.h>
#include <stdbool.h>

#define PACK 27
#define SLOTS (PACK+5)
typedef struct {uint8_t id,count;} stack_t;
extern stack_t pack[PACK];
int room_for(int id);
void collect(int slot,int id);
void inventory_menu(void);
void craft_menu(bool bench);
int craft(int recipe,bool bench,int equip);
int tool_speed(int tool,int block);
void transfer(int src,int dst);
extern int hotbarVals[10];
extern int hotbarSlot;

void init_inventory(void);
void init_hotbar(void);
void invalidate_hotbar(void);
void render_hotbar(void);


#endif
