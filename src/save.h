#ifndef SAVE_H
#define SAVE_H
#include "worldgen.h"
enum { SAVE_OK=1,SAVE_RAM,SAVE_ERROR,SAVE_CONFLICT };
extern int saveBytes;
extern unsigned saveSeed;
extern uint8_t saveSlot;
void scan_slot(void);
bool load_game(void);
uint8_t save_game(void);
bool worlds_menu(void);
bool title_menu(void);
#endif
