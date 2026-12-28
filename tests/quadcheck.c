// Standalone CEdev test. Compile as main.c with quad.asm and GraphX.
#include <graphx.h>
#include <string.h>
typedef struct {uint8_t x,y;} pt;
extern void quad(const pt *,const pt *,const pt *,const pt *,const uint8_t *);
uint8_t rasterWork[720],*pigMap,*pigOut,pigDistance;
int pigRowStep;
bool menuEdges,opaqueBar;
static uint8_t terrain[1200],tile[64];
volatile uint8_t report[2];

static void draw(int x,int y,int n){
    x+=47; // Horizontal guard band in projectBox.
    pt a={x,y},b={x+n,y},c={x+n,y+n},d={x,y+n};
    quad(&a,&b,&c,&d,tile);
}
static uint8_t check(void){
    uint8_t *page=(uint8_t*)gfx_vbuffer;
    pigOut=page;
    pigMap=terrain;
    pigRowStep=319;
    memset(terrain,255,sizeof terrain);
    memset(page,0,76800);
    pigDistance=12;
    for(int i=0;i<64;i++)tile[i]=i+1;
    draw(0,0,8);
    for(int y=0;y<16;y++)for(int x=0;x<16;x++)
        if(page[y*320+x]!=tile[(y>>1)*8+(x>>1)])return 1;
    report[1]++;
    // A long span must still reach the last texel on both axes.
    draw(48,20,50);
    if(page[40*320+96]!=1 || page[139*320+195]!=64)return 6;
    // Exactly half the face is visible. It must sample the same
    // columns as the uncropped face without touching adjacent rows.
    draw(-25,20,50);
    draw(135,20,50);
    for(int y=40;y<140;y++){
        uint8_t *r=page+320*y;
        if(memcmp(r,r+146,50) || memcmp(r+270,r+96,50) || r[50] || r[269])return 7;
    }
    memset(page+20*320,0,140*320);
    terrain[0]=2;
    memset(tile,88,sizeof tile);
    draw(0,0,8);
    if(page[0]!=1 || page[7]!=4 || page[8]!=88 || page[8*320]!=88)return 2;
    report[1]++;
    menuEdges=true;
    draw(0,16,8);
    draw(152,112,8);
    if(!page[35*320+15] || page[36*320+8] || !page[36*320+7] ||
       page[239*320+311] || !page[239*320+312])return 3;
    report[1]++;
    menuEdges=false;
    opaqueBar=true;
    draw(40,100,8);
    if(page[208*320+88] || !page[208*320+87] || !page[207*320+88])return 4;
    report[1]++;
    opaqueBar=false;
    pigOut=page+320;
    pigRowStep=-1;
    draw(70,112,8);
    for(int y=224;y<240;y++)for(int x=140;x<156;x++)
        if(page[320*y+x]!=(y&1?88:0))return 5;
    report[1]++;
    return 0xa5;
}
int main(void){
    gfx_Begin();
    gfx_SetDrawBuffer();
    report[0]=check();
    for(;;){}
}
