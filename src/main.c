#include <graphx.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "render.h"
#include "inventory.h"
#include "options.h"
#include "texture.h"

chunk_t world;
player_t pc;

// Input is latched during the hot loop so a short tap is not lost between frames.
static uint8_t queued[8];
uint8_t keys[8];
bool sample_keys(void){
    kb_Scan();
    uint8_t any=0;
    for(int i=1;i<8;i++){
        queued[i]|=kb_Data[i];
        any|=queued[i];
    }
    return any!=0;
}
bool clear_pending(void){return queued[6]&kb_Clear;}
static void read_input(void){
    sample_keys();
    for(int i=1;i<8;i++){ keys[i]=queued[i]; queued[i]=0; }
}
int main(void){
    gfx_Begin();
    gfx_SetDrawBuffer();
    gfx_SetTextTransparentColor(253); gfx_SetTextBGColor(253);
    init_trig_tables();
    init_options(); init_inventory(); init_hotbar();
    init_tiles(); generate_chunk(&world); player_init(&pc);
    bool initial=true;
    static const uint8_t scales[]={4,8,5,4,2,1};
    for(;;){
        read_input();
        if(keys[6]&kb_Clear)break;
        player_update(&pc);
        bool adaptive=opt_render_resolution==0;
        int scale=scales[opt_render_resolution];
        if(adaptive && !initial && moving())scale=opt_motion;
        initial=false;
        if(!render_scene(&pc,&world,scale,false))break;
        render_hotbar();
        gfx_SwapDraw();
        if(!adaptive || sample_keys())continue;
        // A stationary camera gets a sharper view. Abandon offscreen work on input.
        if(scale>4){
            if(!render_scene(&pc,&world,4,true))continue;
            render_hotbar(); gfx_SwapDraw();
        }
        if(!render_scene(&pc,&world,2,true))continue;
        render_hotbar(); gfx_SwapDraw();
        while(!sample_keys())delay(5);
    }
    gfx_End();
    return 0;
}
