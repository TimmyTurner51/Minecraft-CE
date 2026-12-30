#ifndef MCCE_PIGS_H
#define MCCE_PIGS_H
#include "worldgen.h"
extern uint8_t pigCount;
extern bool herdNear;
extern int pigVisible,pigTop,pigBottom;
extern uint8_t hearts;
void sun_resume(void);
void skip_time(void);
void strike(int ticks);
void populate(void);
void mob_hud(void);
void pigs_init(void);
void pigs_reset(void);
void pigs_step(int ticks);
void pigs_view(const player_t *p, int focal,bool idle);
void pigs_draw(void);
void pigs_present(void);
void pigs_refine(void);
void pigs_idle(void);
void pigs_start_row(int scale);
void pigs_depth(int y,int scale);
extern uint8_t *pigDepth;
#endif
