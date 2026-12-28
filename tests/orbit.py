"""In a fresh source copy, prepare a 20-pose orbit for capture.py."""
from pathlib import Path
p=Path('src/main.c')
s=p.read_text()
a=s.index('        int walk=i<6')
b=s.index('        world_follow(',a)
p.write_text(s[:a]+"""        extern void orbit(player_t *,int);
        orbit(&camera,i);
"""+s[b:])
p=Path('src/pigs.c')
p.write_text(p.read_text()+"""
void orbit(player_t *p,int i){
    if(!i){
        pigCount=1;
        pigs[0].x=1792;
        pigs[0].z=940;
        pigs[0].timer=120;
    }
    int yaw=(270+18*i)%360;
    *p=(player_t){pigs[0].x-q10(550,sine(yaw)),10864,pigs[0].z-q10(550,cosine(yaw)),yaw,-30};
}
""")
