"""Profile the open backpack in a separate CEmu build with -DMENU_PROFILE."""
from pathlib import Path
import json,re,struct,subprocess,sys,tempfile
rom,libs=sys.argv[1:3]
walk_only='--walk-only' in sys.argv[3:]
symbols=dict(re.findall(r'^_(\w+)\s+= ([A-F0-9]+)',Path('bin/MCCE.map').read_text(),re.M))
game=Path('bin/MCCE.8xp').resolve()
for live in (False,True):
    seq=['action|launch','delay|6000']
    def tap(key,wait=230,hold=98):
        seq.extend(['hold|'+key,'delay|'+str(hold),'release|'+key,'delay|'+str(wait)])
    if live:
        tap('3',430);tap('up');tap('right');tap('clear',2400)
    tap('1',550);tap('enter',3000)
    if '--look-down' in sys.argv[3:]:
        tap('down',2150,830)
    tap('1',480)
    # Walk in each direction for about two seconds. Six right taps and six left taps, interleaved
    # with forward/back movement. Short taps deliberately span less than a frame.
    for direction,arrow in [('mode','right'),('apps','left')]:
        seq.append('hold|'+direction)
        if walk_only:
            seq.append('delay|2000')
        else:
            for _ in range(6):tap(arrow,254,45)
        seq.append('release|'+direction)
        seq.append('delay|260')
        seq.append('hash|'+direction)
    seq.append('hash|stats')
    hashes={k:dict(start='0x'+symbols['menuProfile' if k=='stats' else 'pc'],size=20 if k=='stats' else 16,description=k,expected_CRCs=['00000000']) for k in ['stats','mode','apps']}
    cfg=dict(rom=Path(rom).as_posix(),transfer_files=[Path(libs).as_posix(),game.as_posix()],target=dict(name='MCCE',isASM=True),delay_after_step=5,sequence=seq,hashes=hashes)
    with tempfile.TemporaryDirectory() as folder:
        d=Path(folder)
        (d/'profile.json').write_text(json.dumps(cfg))
        subprocess.run(['cemu-autotester','-d',str(d/'profile.json')],cwd=d,capture_output=True,timeout=90)
        def read(k):
            return next(d.glob('failure_hash'+k+'_num*_dump.bin')).read_bytes()
        frames,taps,total,latency,worst=struct.unpack('<5I',read('stats'))
        a,b=[struct.unpack('<iiihh',read(k)) for k in ('mode','apps')]
        print('live',live,'frames',frames,'taps',taps,'positions',a,b,'ticks',total,latency,worst,flush=True)
        assert taps==(0 if walk_only else 12) and (a!=b)==live and (frames>0)==live
        print('completed draw ms',round(total/32.768/frames,2) if frames else 0,
              'key detection to swap ms avg/max',round(latency/32.768/taps,2) if taps else None,round(worst/32.768,2),flush=True)
