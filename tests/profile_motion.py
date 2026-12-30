"""Run five fixed motion routes in an isolated CEdev build.

From the project root, run python tests/profile_motion.py ROM clibs.8xg.
The eight columns are measured inside CEmu using the 32768 Hz clock.
"""
from pathlib import Path as P
import sys,shutil,re,json,tempfile,subprocess,struct,statistics

def prep(d):
    shutil.copytree('src',d/'src',dirs_exist_ok=True)
    for file in ['icon.png','makefile']:shutil.copy(file,d)
    actors=d/'src/pigs.c'
    actors.write_text(actors.read_text()+"""
void fixture(int route){
    if(route==3){pigs[0].type=COW;pigs[1].type=SHEEP;pigs[2].type=HEN;}
    if(route==4){
        time_of_day(1920);
        memcpy(pigs,start,sizeof pigs);
        pigs[0].type=ZOMBIE;
        pigs[1].type=SPIDER;
        pigs[2].type=SHEEP;
        pigs[0].timer=pigs[1].timer=0;
    }
}
""")
    s=(d/'src/main.c').read_text()
    a=s.index('    // Warm up the world')
    b=s.index('    gfx_End();',a)
    s=s[:a]+"""
    extern volatile uint32_t stats[88][8];
    extern int n;
    for(int route=0;route<5;route++){
        extern void fixture(int);
        pigs_reset();
        fixture(route);
        player_init(&pc);
        pigCount=route?3:0;
        pc=(player_t){1840,10906,32,9,-12};
        if(route==2)pc=(player_t){1920,55*256+128,1056,12,-79};
        world_follow(&world,pc.x>>8,pc.y>>8,pc.z>>8);
        render_scene(&pc,&world,8,false);
        render_hotbar();
        gfx_SwapDraw();
        int frames=route==2?24:16;
        for(int j=0;j<frames;j++,n++){
            if(route==2)pc.y=55*256+128-140*j;
            else pc=(player_t){1840+j*12,10906,32+j*13,9+j/3,-12};
            uint32_t t=clock();
            pigs_step(3);
            stats[n][0]=clock()-t;
            render_scene(&pc,&world,8,false);
            render_hotbar();mob_hud();
            gfx_SwapDraw();
            stats[n][7]=clock()-t;
            if((route==1 || route>=3) && pigVisible!=3){captured=255;for(;;){}}

        }
    }
    captured=88;
    for(;;){}
"""+s[b:]
    (d/'src/main.c').write_text(s)
    p=d/'src/render.c'
    s=p.read_text().replace('#include <graphx.h>','#include <graphx.h>\n#include <time.h>\nvolatile uint32_t stats[88][8];\nint n;')
    def mark(a,b):
        nonlocal s
        assert a in s,a
        s=s.replace(a,b,1)
    mark('    start_scan();','    uint32_t t=clock();\n    start_scan();')
    mark('    bool dirty=ceilingDirty;', '    stats[n][1]=clock()-t;t=clock();\n    bool dirty=ceilingDirty;')
    mark('    pigs_view(', '    stats[n][2]=clock()-t;t=clock();\n    pigs_view(')
    mark('    pigDepth=NULL;','    stats[n][3]=clock()-t;t=clock();\n    pigDepth=NULL;')
    mark('    row_t *r=rows;', '    stats[n][4]=clock()-t;t=clock();\n    row_t *r=rows;')
    mark('    if(herdNear && !(refine && scale==2))pigs_draw();','    stats[n][5]=clock()-t;t=clock();\n    if(herdNear && !(refine && scale==2))pigs_draw();\n    stats[n][6]=clock()-t;')
    p.write_text(s)

def run(build,rom,libs):
    symbols=dict(re.findall(r'^_(\w+)\s+= ([A-F0-9]+)',(build/'bin/MCCE.map').read_text(),re.M))
    h={k:dict(description=k,start="0x"+symbols[k],size=n,expected_CRCs=["00000000"]) for k,n in [('captured',1),('stats',88*8*4)]}
    with tempfile.TemporaryDirectory() as td:
        d=P(td)
        cfg=dict(rom=rom.as_posix(),transfer_files=[libs.as_posix(),(build/'bin/MCCE.8xp').resolve().as_posix()],target=dict(name="MCCE",isASM=True),delay_after_step=5,sequence=['action|launch','delay|28000','hash|captured','hash|stats'],hashes=h)
        f=d/'measure.json';f.write_text(json.dumps(cfg))
        r=subprocess.run(['cemu-autotester','-d',str(f)],cwd=d,capture_output=True,timeout=80)
        def read(k):return next(d.glob('failure_hash'+k+'_num*_dump.bin')).read_bytes()
        assert read('captured')==bytes([88]), 'Motion capture incomplete or fewer than three pigs projected'
        rows=[[v/32.768 for v in row] for row in struct.iter_unpack('<8I',read('stats'))]
        print('ms: AI world cache projection setup terrain pigs total')
        for name,group in [('empty',rows[:16]),('herd',rows[16:32]),('dive',rows[32:56]),('cow sheep hen',rows[56:72]),('night',rows[72:])]:
            avgs=[statistics.mean(col) for col in zip(*group)]
            print(name,' '.join('%.2f'%v for v in avgs),'FPS %.3f'%(1000/avgs[-1]),'peak %.1f'%max(row[-1] for row in group))
        print('Dive frame times',*[round(row[-1]) for row in rows[32:56]])

if __name__ == "__main__":
    if len(sys.argv)!=3:
        raise SystemExit(__doc__)
    with tempfile.TemporaryDirectory() as td:
        build=P(td)
        prep(build)
        subprocess.run(["make","-j4","CFLAGS=-Wall -Wextra -Oz -DCAPTURE"], cwd=build,check=True)
        run(build,P(sys.argv[1]).resolve(),P(sys.argv[2]).resolve())
