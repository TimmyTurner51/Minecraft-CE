#include <graphx.h>
#include <string.h>
#include <keypadc.h>
#include <sys/timers.h>
#include "render.h"
#include "pigs.h"
#include "inventory.h"
#include "ui.h"
#include "blocks.h"
#include "options.h"
#include "texture.h"
#include "save.h"

world_t world;
player_t pc;

// Input is latched during the hot loop so a short tap is not lost between frames.
static uint8_t queued[8];
uint8_t keys[8];
static bool latch_keys(void){
    if(uiActive)return ui_poll();
    uint8_t any=0;
    #pragma clang loop unroll(full)
    for(int i=1;i<8;i++){
        queued[i]|=kb_Data[i];
        any|=queued[i];
    }
    return any!=0;
}
bool sample_keys(void){
    kb_Scan();
    return latch_keys();
}
// Start a single hardware scan and let the next rows hide its latency.
// Read only complete scans. No timers or interrupt masks are changed.
void start_scan(void){ kb_SetMode(MODE_2_SINGLE); }
bool poll_scan(void){
    return kb_GetMode()==MODE_0_IDLE && latch_keys();
}
bool clear_pending(void){return queued[6]&kb_Clear;}
#ifndef CAPTURE
static void read_input(void){
    sample_keys();
    for(int i=1;i<8;i++){ keys[i]=queued[i]; queued[i]=0; }
    // Mining needs a continuous hold. Discard taps that ended during a render.
    keys[1]=(keys[1]&~kb_Del)|(kb_Data[1]&kb_Del);
}
#endif
#include <time.h>
#ifdef CAPTURE
volatile uint32_t ticks[20];
volatile uint8_t targets[20][4];
volatile uint8_t captured;
#endif
#ifndef CAPTURE
static bool coords, valley, usingTable;
static unsigned panFPS;  // hundredths, displayed until the next input
static void hud(void){
    render_hotbar();mob_hud();
    if(coords){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(4,4,300,14);
        gfx_SetTextFGColor(5);
        gfx_PrintStringXY("X ",8,7);gfx_PrintInt(pc.x>>8,1);
        gfx_PrintString("  Y ");gfx_PrintInt(pc.y>>8,1);
        gfx_PrintString("  Z ");gfx_PrintInt(pc.z>>8,1);
        gfx_PrintString("   Seed ");gfx_PrintUInt(worldSeed,1);
    }
    if(flying){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(265,21,39,13);
        gfx_SetTextFGColor(4);gfx_PrintStringXY("FLY",274,24);
    }
    if(panFPS){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(4,38,176,14);
        gfx_SetTextFGColor(4);
        gfx_PrintStringXY(valley?"Valley turn  ":"Cabin walk  ",8,41);
        gfx_PrintUInt(panFPS/100,1);
        gfx_PrintString(".");
        gfx_PrintUInt(panFPS%100,2);
        gfx_PrintString(" FPS");
    }
    if(hasBestFace && !miningStage &&
       world_read(&world,selectedBlockX,selectedBlockY,selectedBlockZ)==BLOCK_TABLE){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(113,190,94,13);
        gfx_SetTextFGColor(4);gfx_PrintStringXY("2  Craft",132,193);
    }
    if(miningStage){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(142,132,36,5);
        gfx_SetColor(4);gfx_FillRectangle_NoClip(144,133,4*miningStage,3);
    }
    if(editFull||packFull){
        gfx_SetColor(0);gfx_FillRectangle_NoClip(4,20,165,14);
        gfx_SetTextFGColor(4);gfx_PrintStringXY(packFull?"Inventory full":"Edit limit reached",8,23);
    }
}
static void home(void){
    player_t dest;
    player_init(&dest);
    if(player_arrive(&dest,false,false))pc=dest;
    else world_follow(&world,pc.x>>8,pc.y>>8,pc.z>>8);
}

// Power-of-two clock units keep the simulation independent of redraws.
// Drop long stalls, menu time and idle time instead of replaying them.
static uint32_t lastTime;
static bool timed;
static int elapsed_ticks(void){
    uint32_t now=clock();
    if(!timed){
        timed=true;
        lastTime=now;
        return 2;
    }
    uint32_t n=(now-lastTime)>>10;
    if(n>8){lastTime=now;return 8;}
    lastTime+=n<<10;
    return n;
}
// In an open backpack the four movement keys can still walk in Live mode.
// Never pass menu navigation, crafting, edit, jump or flight keys to physics.
static void overlay_step(int mode){
    if(mode==UI_STILL){
        render_scene(&pc,&world,4,false);
        return;
    }
    memset(keys,0,sizeof keys);
    if(mode==UI_WALK){
        keys[1]=kb_Data[1]&kb_Mode;
        keys[2]=kb_Data[2]&kb_Alpha;
        keys[3]=kb_Data[3]&kb_Apps;
        keys[4]=kb_Data[4]&kb_Stat;
    }
    // Keep the player in reach of an open crafting table, even mid-jump.
    int dt=elapsed_ticks();
    if(!usingTable)player_update(&pc,dt);
    pigs_step(dt);
#if defined(MENU_PROFILE) && defined(FULL_REDRAW)
    // Diagnostic only. Draw the normal moving view, restore the panel.
    menuEdges=false;
    if(render_scene(&pc,&world,8,true))gfx_BlitRectangle(gfx_screen,8,36,304,204);
    menuEdges=true;
#else
    render_scene(&pc,&world,4,true);
#endif
}
static void begin_menu(void){
    ui_begin();
    memset(queued,0,sizeof queued);
    timed=false;
    player_release();
    backdrop=true;
    opaqueBar=false;
}
static void end_menu(void){
    ui_end();
    if(!liveMenus)sun_resume();
    timed=false;
    backdrop=menuEdges=false;
    opaqueBar=true;
    invalidate_hotbar();
    memset(keys,0,sizeof keys);
    memset(queued,0,sizeof queued);
    player_release();
}
static bool startup(void){
    begin_menu();
    coords=false;
    world_new(84);pigs_reset();
    player_init(&pc);
    init_hotbar();hotbarSlot=0;
    bool play=title_menu();
    end_menu();
    if(play)pigs_reset();
    if(play && !player_arrive(&pc,false,true))home();
    return play;
}
#endif
static bool tour(bool high){
    player_t camera;
    int altitude=high?world_surface(77,-104)+11:0;
#ifndef CAPTURE
    uint32_t total=0;
#endif
    for(int i=0;i<20;i++){
        int walk=i<6?0:i-6;
        camera.x=1920+walk*56;
        camera.z=352+walk*128;
        camera.y=BASE_Y*256+2714;
        camera.yaw=i<6?(352+5*i)%360:22-(walk>9?(walk-9)*5:0);
        camera.pitch=i<6?5-i*2:-7;
        if(high)camera=(player_t){77*256+128,altitude*256+128,-104*256+128,25+i*5,-20};
        world_follow(&world,camera.x>>8,camera.y>>8,camera.z>>8);
        if(world_read(&world,camera.x>>8,camera.y>>8,camera.z>>8))break;
#ifndef CAPTURE
        read_input();
        if(keys[6]&kb_Clear)return false;
        if(moving())break;
#endif
        uint32_t t=clock();
        pigs_step(3);
        if(!render_scene(&camera,&world,8,false))return false;
        render_hotbar();
        gfx_SwapDraw();
#ifdef CAPTURE
        ticks[i]=clock()-t;
        targets[i][0]=hasBestFace?selectedBlockX:255;
        targets[i][1]=hasBestFace?selectedBlockY:255;
        targets[i][2]=hasBestFace?selectedBlockZ:255;
        targets[i][3]=hasBestFace?selectedFace:255;
        captured++;
        do{kb_Scan();}while(!(kb_Data[6]&kb_Enter));
        do{kb_Scan();}while(kb_Data[6]&kb_Enter);
#else
        // Cabin includes all 20 poses. Valley retains the 19-frame steady turn.
        if(!high || i){
            total+=(uint32_t)clock()-t;
            if(i==19 && total){
                valley=high;
                panFPS=((high?62259200UL:65536000UL)+total/2)/total;
            }
        }
#endif
    }
    return true;
}
int main(void){
    gfx_Begin();
    gfx_SetDrawBuffer();
    gfx_SetTextTransparentColor(253); gfx_SetTextBGColor(253);
    opaqueBar=true;
    init_trig_tables();
    init_options(); init_inventory(); init_hotbar();
    init_tiles();ui_init();pigs_init();
#ifdef CAPTURE
    world_new(84);pigs_reset();player_init(&pc);player_arrive(&pc,false,false);
    while(kb_AnyKey()){}
    // Warm up the world cache and first-crossing tables before timing.
    render_scene(&pc,&world,8,false);
#ifdef HORIZON
    tour(true);
#else
    tour(false);
#endif
    gfx_End();
    return 0;
#else
    if(!startup()){gfx_End();return 0;}
    bool initial=true;
    for(;;){
        read_input();
        if(keys[6]&kb_Clear)break;
        panFPS=0;
        if(keys[3]&kb_0){
            coords=!coords;
            do{kb_Scan();}while(kb_IsDown(kb_Key0));
        }
        if((keys[4]&(kb_2|kb_Prgm)) || (keys[3]&kb_1) || (keys[5]&kb_Vars)){
            bool bench=hasBestFace &&
                world_read(&world,selectedBlockX,selectedBlockY,selectedBlockZ)==BLOCK_TABLE;
            bool title=false;
            begin_menu();
            menuEdges=true;
            // A plain gameplay frame is already a usable frozen backdrop.
            // Repaint the margins only when an old HUD would show through.
            if(coords||flying){
                render_scene(&pc,&world,4,false);
                uiPrimed=true;
            }
            usingTable=bench && (keys[4]&kb_2);
            uiStep=overlay_step;
            if(keys[4]&kb_2)craft_menu(bench);
            else if(keys[3]&kb_1)inventory_menu();
            else if(keys[4]&kb_Prgm)title=worlds_menu();
            else options_menu();
            end_menu();
            if(title){
                if(!startup())break;
            }else if(!world.ready){
                pigs_reset();
                if(!player_arrive(&pc,false,true))home();
            }
            initial=true;
        }else if((keys[4]&kb_8)||(keys[3]&kb_7)){
            // Fixed coordinates outside the shared cabin clearing for seed comparisons.
            int x=77,z=-104;
            int y=world_surface(x,z)+((keys[3]&kb_7)?11:4);
            player_t dest={x*256+128,y*256+128,z*256+128,25,-20};
            if(player_arrive(&dest,true,false)){
                pc=dest;
                coords=true;
            }
            initial=true;
        }else if(keys[5]&kb_9){
            home(); initial=true;
        }else if((keys[6]&kb_Enter)||(keys[5]&kb_6)){
            player_release();
            if(!tour((keys[5]&kb_6)!=0))break;
            initial=true;
        }else {
            int dt=elapsed_ticks();
            player_update(&pc,dt);
            pigs_step(dt);
        }
        if(!hearts){
            // Keep the inventory and edits. Respawn in daylight.
            home();pigs_reset();initial=true;
        }
        if(initial){timed=false;player_release();populate();}
        bool airborne=!grounded && !flying;
        int scale=airborne || (!initial && moving())?8:4;
        initial=false;
        if(!render_scene(&pc,&world,scale,false))break;
        hud();
        if(scale==4 && herdNear)pigs_present();else gfx_SwapDraw();
        // Continue simulation between frames even with no keys held.
        if(airborne || miningStage || packFull || sample_keys())continue;
        // A stationary camera gets a sharper view. Abandon offscreen work on input.
        if(scale>4){
            if(!render_scene(&pc,&world,4,true))continue;
            hud();
            if(herdNear)pigs_present();else gfx_SwapDraw();
        }
        // Input during a long polish pass starts a fresh player clock.
        timed=false;
        if(!render_scene(&pc,&world,2,true))continue;
        hud();
        if(!herdNear)gfx_SwapDraw();
        pigs_idle();
        timed=false;
        player_release();
        if(!hearts){home();pigs_reset();initial=true;}
    }
    gfx_End();
    return 0;
#endif
}
