"""Exercise unmodified play code through CEmu. Run after building MCCE."""
import re,sys,tempfile,subprocess,json
from pathlib import Path as P

symbols=dict(re.findall(r'^_(\w+)\s+= ([A-F0-9]+)',P('bin/MCCE.map').read_text(),re.M))
seq=['action|launch','delay|5500']
hashes={}
def tap(k,wait,hold=110):
    seq.extend(['hold|'+k,'delay|'+str(hold),'release|'+k,'delay|'+str(wait)])
def snap(name):
    for k,n in [('sunTime',3),('hearts',1),('night',1),('pigs',39),('pc',16)]:
        key=name+k
        hashes[key]=dict(start='0x'+symbols[k],size=n,description=key,expected_CRCs=['00000000'])
        seq.append('hash|'+key)
tap('1',550)
tap('enter',3600)
snap('home')
tap('down',1700,240)
snap('tilt')
tap('3',2300)
snap('dark')
for i in range(6):
    if i==3:
        # The zombie was in front of the crosshair. Pitch down to the spider.
        tap('down',380,210)
        snap('aim')
    tap('4',280,450)
    snap('hit'+str(i))
tap('3',1800)
snap('day')
tap('8',3200)
snap('away')
tap('9',2800)
tap('3',3100)
snap('danger')
seq.append('delay|10100')
snap('reset')
cfg=dict(rom=P(sys.argv[1]).as_posix(),transfer_files=[P(sys.argv[2]).as_posix(),P('bin/MCCE.8xp').resolve().as_posix()],target=dict(name='MCCE',isASM=True),delay_after_step=5,sequence=seq,hashes=hashes)
with tempfile.TemporaryDirectory() as tmp:
    d=P(tmp)
    f=d/'actors.json'
    f.write_text(json.dumps(cfg))
    # Zero CRCs request symbol dumps. Assertions below inspect the fields.
    run=subprocess.run(['cemu-autotester','-d',str(f)],cwd=d,capture_output=True,timeout=180)
    assert run.returncode==len(hashes), (run.returncode,run.stdout[-400:],run.stderr[-300:])
    def read(k):
        return next(d.glob('failure_hash'+k+'_num*_dump.bin')).read_bytes()
    def number(a):return int.from_bytes(a,'little',signed=True)
    def obs(name):
        b=read(name+'pigs')
        pack=[(number(b[i:i+3]),number(b[i+3:i+6]),*b[i+10:i+13]) for i in range(0,39,13)]
        print(name,number(read(name+'sunTime')),number(read(name+'hearts')),number(read(name+'night')),pack)
        return pack
    home=obs('home')
    obs('tilt')
    dark=obs('dark')
    hits=[obs('hit'+str(i)) for i in range(6)]
    print('pitch',number(read('darkpc')[14:]),number(read('aimpc')[14:]))
    day=obs('day')
    away=obs('away')
    obs('danger')
    obs('reset')
    assert {0,1,4}=={a[3] for a in home if a[2]}
    assert [a[3] for a in dark[:2]]==[2,3] and number(read('darknight'))
    assert hits[0][0][4]<dark[0][4] and all(h[1][4]==2 for h in hits[:3])
    assert number(read('aimpc')[14:]) < -30
    assert any(not wave[0][2] and not wave[1][2] for wave in hits)
    assert not number(read('daynight')) and all(a[3] in (0,1,4,5) for a in day if a[2])
    assert sum(a[2]!=0 for a in away)>=2
    assert any(a[3]==5 and a[2] for a in away)
    assert all(abs((x>>8)-77)<=13 and abs((z>>8)+104)<=13 for x,z,y,_,_ in away if y)
    assert number(read('dangerhearts'))<5 and number(read('dangernight'))
    assert number(read('resethearts'))==5 and not number(read('resetnight'))
    assert read('resetpc')==read('homepc')
    print('Spawning, combat, travel and respawn passed')
