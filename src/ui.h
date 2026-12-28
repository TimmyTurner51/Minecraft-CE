#ifndef MCCE_UI_H
#define MCCE_UI_H
#include <stdbool.h>
enum {INK=0,GOLD=4,WHITE=5,PAPER,CREAM,RIM,UMBER,WELL,STONE,FOREST,MOSS,LIME,ERROR_RED};
void ui_init(void);
void box(int c,int x,int y,int w,int h);
void text_at(int c,int x,int y,const char *s);
void center(int c,int mid,int y,const char *s);
void bevel(int x,int y,int w,int h,int fill,int top,int edge);
void socket(int x,int y,int size,int state);
void button(int x,int y,int w,int h,bool active);
void hint(int col,int row,const char *key,const char *action);
void panel(const char *title);
#include <stdint.h>
extern uint8_t uiKeys[8];
extern bool uiActive,liveMenus,uiPrimed;
enum {UI_STILL, UI_GRAVITY, UI_WALK};
extern void (*uiStep)(int mode);
#define ui_down(k) (uiKeys[(k)>>8] & (k))
void ui_begin(void);
void ui_end(void);
bool ui_poll(void);
void ui_wait(bool walk);
void ui_adjust(void);
#endif
