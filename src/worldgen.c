#include "worldgen.h"
#include <string.h>
static void tree(chunk_t *w,int x,int z,int h){
    for(int i=-2;i<=2;i++)for(int j=-2;j<=2;j++){
        if(i*i+j*j>5)continue;
        w->blocks[x+i][h+3][z+j]=4;
        w->blocks[x+i][h+4][z+j]=4;
        if(i*i+j*j<3)w->blocks[x+i][h+5][z+j]=4;
    }
    for(int k=1;k<=4;k++)w->blocks[x][h+k][z]=3;
}
void generate_chunk(chunk_t *w){
    memset(w,0,sizeof *w);
    for(int x=0;x<16;x++)for(int z=0;z<16;z++){
        int h=8+(x<=3&&z>=6)+(z>=13&&x<7);
        for(int y=0;y<h;y++)w->blocks[x][y][z]=y>=6?2:6;
        w->blocks[x][h][z]=1;
        if((z>2&&z<=9)&&(x==8||x==9))w->blocks[x][8][z]=2;
    }
    tree(w,3,8,9); tree(w,5,13,9); tree(w,13,5,8);
    // Open doorway and windows, stone footings and stepped overhanging roof.
    for(int x=8;x<=12;x++)for(int z=9;z<=13;z++){
        w->blocks[x][8][z]=5;
        for(int y=9;y<=11;y++){
            int edge=x==8||x==12, end=z==9||z==13;
            if(!edge&&!end)continue;
            if(z==9&&x==10&&y<=10)continue;
            if(y==10&&((edge&&z==11)||(end&&(x==9||x==11))))continue;
            w->blocks[x][y][z]=(edge&&end)?3:y==9?6:5;
        }
    }
    for(int x=7;x<=13;x++)for(int z=8;z<=14;z++){
        int d=x<10?10-x:x-10;
        w->blocks[x][14-d][z]=3;
        if(z==9||z==13)for(int y=12;y<14-d;y++)w->blocks[x][y][z]=5;
    }
    w->blocks[6][9][6]=1; w->blocks[5][9][6]=1;
    w->blocks[5][9][7]=1; w->blocks[5][10][7]=1;
}
