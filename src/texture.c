#include <graphx.h>
#include "texture.h"
#include "blocks.h"

enum { GRASS, SIDE, SOIL, BARK, RINGS, LEAF, PLANK, STONE, NUM_TILES };
typedef uint8_t shade_bank[3][NUM_TILES][256];
static uint8_t storage[sizeof(shade_bank)+255];
static shade_bank *bank;
#define tiles bank[0]
uint8_t *faceTiles[8][6];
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
            int soil=base+5+tone;
            int grass=base+(noise(x/2,y)%3)+(n%3);
            int lip=3+(noise(x/2,13)%3);
            int ring=mag(2*x-15)>mag(2*y-15)?mag(2*x-15):mag(2*y-15);
            tiles[s][GRASS][i]=grass;
            tiles[s][SOIL][i]=soil;
            tiles[s][SIDE][i]=y<lip?grass:y==lip?base+5:soil;
            tiles[s][BARK][i]=base+10+((noise(x,0)%4+(noise(x,y/5)&1)));
            tiles[s][RINGS][i]=ring==15?base+10:base+15+((ring/2)%3)+(n&1);
            tiles[s][LEAF][i]=base+20+(n<38?0:1+((group+n/3)%4));
            tiles[s][PLANK][i]=base+25+((y%4==0||((x+(y/4)*5)&15)==0)?0:y%4==1?4:2+(n&1));
            tiles[s][STONE][i]=base+30+((y%8==0||((x+(y/8)*4)&7)==0)?0:1+(group%3)+(n&1));
        }
    }
    for(int type=0;type<8;type++)for(int f=0;f<6;f++){
        int s=f==FACE_TOP?0:(f==FACE_FRONT||f==FACE_BACK)?1:2;
        int tile=type==1?(f==FACE_TOP?GRASS:f==FACE_BOTTOM?SOIL:SIDE):
                 type==3?(f<2?RINGS:BARK):type==4?LEAF:type==5?PLANK:type==6?STONE:SOIL;
        faceTiles[type][f]=tiles[s][tile];
    }
}
