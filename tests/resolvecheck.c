// Standalone CEdev test. Compile as main.c with resolve.asm and GraphX.
#include <graphx.h>
#include <string.h>
extern void resolve(void);
uint8_t *dest,*upper,*lower,clipBar,zoom,tallCell;
bool menuEdges;
static uint8_t store[511],records[2][33*8];
volatile uint8_t report[2];

static uint8_t check(void){
    uint8_t *tile=(uint8_t*)(((uintptr_t)store+255)&~(uintptr_t)255);
    for(int i=0;i<256;i++)tile[i]=i;
    for(int row=0;row<2;row++)for(int x=0;x<33;x++){
        uint8_t *hit=records[row]+x*8;
        hit[0]=0;
        hit[1]=1;
        hit[2]=x*64;
        hit[3]=row*64;
        memcpy(hit+4,&tile,sizeof tile);
        hit[7]=16;
    }
    upper=records[0];lower=records[1];
    dest=(uint8_t*)gfx_vbuffer+320;
    memset(dest-320,255,17*320);
    zoom=10;tallCell=1;
    resolve();
    for(int x=0;x<320;x++)if(dest[x-320]!=255||dest[x+15*320]!=255)return 1;
    report[1]++;
    // Four rows of samples occupy 4, 4, 4 and 3 LCD lines.
    for(int v=0;v<4;v++){
        for(int y=v*4;y<v*4+4&&y<15;y++)for(int x=0;x<320;x++){
            int u=(x/10)*4+2*(x%10>=5)+(x%5>=3);
            if(dest[y*320+x]!=(v*16+(u&15)))return 2+v;
        }
        report[1]++;
    }
    return 0xa5;
}
int main(void){
    gfx_Begin();
    gfx_SetDrawBuffer();
    report[0]=check();
    for(;;){}
}
