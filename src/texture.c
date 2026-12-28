#include <graphx.h>
#include "texture.h"
#include "blocks.h"
#include <string.h>

enum { GRASS, SIDE, SOIL, BARK, RINGS, LEAF, PLANK, STONE, NUM_TILES };
// Store only face/shade pairs used by the block set. Each page is
// still aligned for direct low-byte UV indexing in the renderer.
typedef uint8_t shade_bank[25][256];
static const uint8_t pages[3][NUM_TILES]={
    {0,255,1,255,2,3,4,5},
    {255,6,7,8,255,9,10,11},
    {255,12,13,14,15,16,17,18}
};
// The eight source materials have five tones and three face shades.
#define LIGHT(n) n,n+1,n+1,n+2,n+2
#define DARK(n) n,n,n,n+1,n+1
#define MATERIALS(f) f(184),f(187),f(190),f(193),f(196),f(199),f(202),f(202)
const uint8_t tones[120]={MATERIALS(LIGHT),MATERIALS(DARK),MATERIALS(DARK)};
static uint8_t storage[sizeof(shade_bank)+255];
static shade_bank *bank;
#define tiles bank[0]
uint8_t *faceTiles[9][6];
// 8 original material ramps, five tones each. Shade palettes are contiguous.
static const uint8_t ramp[8][3] = {
 {119,181,61},{144,91,54},{107,66,36},{203,155,90},
 {60,133,52},{177,113,57},{137,144,151},{189,200,169}
};
static int clamp(int v){return v<0?0:v>255?255:v;}
static uint8_t noise(unsigned x,unsigned y){
    unsigned h=(x*131+y*359+73)*4093u;
    h^=h>>7; h*=109u;
    return (h^(h>>8))&255;
}
static int mag(int n){return n<0?-n:n;}
void init_tiles(void){
    // Page-aligned textures allow the sampler to replace L with a UV index.
    bank=(shade_bank *)(((uintptr_t)storage+255)&~(uintptr_t)255);
    for(int i=0;i<12;i++) gfx_palette[16+i]=gfx_RGBTo1555(190-i*10,228-i*6,251-i*2);
    // Haze and grass ramps, cooler and less saturated with distance.
    static const uint8_t hills[][3]={
        {126,164,129},{141,178,154},{157,196,186},{177,215,222},
        {93,144,77},{111,158,90},{129,172,101},{145,183,115},
        {98,147,99},{112,159,110},{128,173,121},{145,185,135},
        {103,151,120},{118,164,130},{132,176,140},{148,189,152},
        {113,159,144},{126,171,154},{139,183,164},{153,194,174},
        {130,175,168},{142,185,177},{153,195,186},{165,205,196}};
    for(unsigned i=0;i<sizeof hills/3;i++)
        gfx_palette[160+i]=gfx_RGBTo1555(hills[i][0],hills[i][1],hills[i][2]);
    // Compress 120 shaded texels to 21 tones per fog band.
    for(int s=0;s<3;s++)for(int i=0;i<21;i++){
        int m=i/3,t=(i%3-1)*23;
        int fog=4+4*s;
        int r=((ramp[m][0]+t)*(16-fog)+133*fog)>>4;
        int g=((ramp[m][1]+t)*(16-fog)+182*fog)>>4;
        int b=((ramp[m][2]+t)*(16-fog)+166*fog)>>4;
        gfx_palette[184+s*21+i]=gfx_RGBTo1555(r,g,b);
    }
    gfx_palette[0]=gfx_RGBTo1555(19,27,34); gfx_palette[1]=gfx_RGBTo1555(22,31,33);
    gfx_palette[2]=gfx_RGBTo1555(51,62,70); gfx_palette[3]=gfx_RGBTo1555(91,109,118);
    gfx_palette[4]=gfx_RGBTo1555(255,208,104); gfx_palette[5]=gfx_RGBTo1555(242,248,250);
    gfx_palette[254]=gfx_palette[255]=0x7fff;
    for(int s=0;s<3;s++){
        int brightness=s==0?256:s==1?220:179;
        int base=32+s*40;
        for(int m=0;m<8;m++)for(int t=0;t<5;t++){
            int v[3];
            for(int k=0;k<3;k++)
                v[k]=clamp(((ramp[m][k]+(t-2)*15)*brightness)>>8);
            gfx_palette[base+5*m+t]=gfx_RGBTo1555(v[0],v[1],v[2]);
        }
        for(int y=0;y<16;y++)for(int x=0;x<16;x++){
            int i=y*16+x, n=noise(x,y), group=noise(x/2,y/2);
            int tone=(n%3)+(group%3);
            // Workbench with a nine-panel top, corner posts, drawers and iron pulls.
            // Keep all texels in the material ramps for the fog lookup.
            int wood=base+15+tone,frame=base+10+(tone>>1);
            int bench;
            if(!s)bench=(!x||!y||x==15||y==15)?frame:
                (x==5||x==10||y==5||y==10)?base+5:wood;
            else if(y<3)bench=y==2?frame:wood;
            else if(x<3||x>12||y==8||y>=14)bench=frame;
            else if(x>=6&&x<10&&(y==5||y==11))bench=base+34;
            else bench=x==3||x==12||y==3||y==9?base+6:base+25+tone;
            tiles[22+s][i]=bench;
            int soil=base+5+tone;
            int grass=base+(noise(x/2,y)%3)+(n%3);
            int lip=3+(noise(x/2,13)%3);
            int ring=mag(2*x-15)>mag(2*y-15)?mag(2*x-15):mag(2*y-15);
            if(pages[s][GRASS]!=255)tiles[pages[s][GRASS]][i]=grass;
            if(pages[s][SOIL]!=255)tiles[pages[s][SOIL]][i]=soil;
            if(pages[s][SIDE]!=255)tiles[pages[s][SIDE]][i]=y<lip?grass:y==lip?base+5:soil;
            if(pages[s][BARK]!=255)tiles[pages[s][BARK]][i]=base+10+((noise(x,0)%4+(noise(x,y/5)&1)));
            if(pages[s][RINGS]!=255)tiles[pages[s][RINGS]][i]=ring==15?base+10:base+15+((ring/2)%3)+(n&1);
            if(pages[s][LEAF]!=255)tiles[pages[s][LEAF]][i]=base+20+(n<38?0:1+((group+n/3)%4));
            if(pages[s][PLANK]!=255)tiles[pages[s][PLANK]][i]=base+25+((y%4==0||((x+(y/4)*5)&15)==0)?0:y%4==1?4:2+(n&1));
            if(pages[s][STONE]!=255)tiles[pages[s][STONE]][i]=base+30+((y%8==0||((x+(y/8)*4)&7)==0)?0:1+(group%3)+(n&1));
        }
    }
    for(int type=0;type<8;type++)for(int f=0;f<6;f++){
        int s=f==FACE_TOP?0:(f==FACE_FRONT||f==FACE_BACK)?1:2;
        int tile=type==1?(f==FACE_TOP?GRASS:f==FACE_BOTTOM?SOIL:SIDE):
                 type==3?(f<2?RINGS:BARK):type==4?LEAF:type==5?PLANK:type==6?STONE:SOIL;
        faceTiles[type][f]=tiles[pages[s][tile]];
        if(type==BLOCK_TABLE && f!=FACE_BOTTOM)faceTiles[type][f]=tiles[22+s];
    }
}

// Only one vertical face can be visible. Reserve three aligned pages for
// the target so interpolated UV samples use the exact same damage mask.
void highlight(int type,int vertical,int stage,int width){
    static int last;
    int key=(width<<8)|(type<<5)|(vertical<<4)|stage;
    if(last==key)return;
    last=key;
    // Growing branches, encoded as 16*y+x texels from the impact outward.
    static const uint8_t crack[]={
        0x78,0x87,0x88,0x97,0x69,0x67,0x98,
        0x59,0x5a,0x4b,0x96,0xa5,0xb5,0xb4,
        0x56,0x55,0x45,0x9a,0x99,0xaa,0xab,
        0x3c,0x3d,0x2e,0xc3,0xd3,0xe2,0x35,
        0x24,0x23,0x12,0xbb,0xcb,0xdc,0xdd,
        0x85,0x84,0x73,0x72,0x9b,0x8c,0x8d,
        0x4a,0x39,0x29,0x18,0xb6,0xc6,0xd7,
        0xe7,0xbd,0xac,0x64,0x62,0x71,0x8e
    };
    for(int i=0;i<3;i++){
        int face=i*2;
        uint8_t *page=tiles[19+i];
        faceTiles[HIGHLIGHT][face]=faceTiles[HIGHLIGHT][face+1]=page;
        memcpy(page,faceTiles[type][i?face:vertical],256);
        for(int n=0;n<stage*7;n++){
            int uv=crack[n];
            if(!(n&1))page[uv+1]=5;
        }
        for(int n=0;n<stage*7;n++)page[crack[n]]=0;
        // At longer reach a single texel can fall between adjacent rays.
        for(int t=0;t<width;t++){
            for(int n=0;n<16;n++){
                page[16*t+n]=page[240-16*t+n]=page[n*16+t]=page[n*16+15-t]=4;
            }
        }
    }
}
