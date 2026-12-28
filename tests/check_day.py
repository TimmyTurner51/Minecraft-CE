"""Time the day clock in an unmodified CE build with its matching map."""
from pathlib import Path
import json,re,subprocess,sys,tempfile

def run():
    symbols=dict(re.findall(r'^_(\w+)\s+= ([A-F0-9]+)',Path('bin/MCCE.map').read_text(),re.M))
    steps=['action|launch','delay|5500']
    hashes={}
    def tap(k,ms):
        steps.extend(['hold|'+k,'delay|110','release|'+k,'delay|'+str(ms)])
    def sample(k):
        hashes[k]=dict(start='0x'+symbols['sunTime'],size=3,description=k,expected_CRCs=['00000000'])
        steps.append('hash|'+k)
    tap('1',550)
    tap('enter',3200)
    sample('start')
    steps.append('delay|5000')
    sample('idle')
    steps.extend(['hold|right','delay|5000','release|right'])
    sample('moving')
    tap('1',800)
    sample('paused')
    steps.append('delay|4000')
    sample('still')
    tap('clear',1800)
    sample('exit')
    tap('vars',540)
    tap('up',260)
    tap('right',350)
    tap('clear',1900)
    tap('1',750)
    sample('live')
    steps.append('delay|5000')
    sample('later')
    cfg=dict(rom=Path(sys.argv[1]).as_posix(),transfer_files=[Path(sys.argv[2]).as_posix(),
        Path('bin/MCCE.8xp').resolve().as_posix()],target=dict(name='MCCE',isASM=True),
        delay_after_step=7,sequence=steps,hashes=hashes)
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        f=d/'sun.json'
        f.write_text(json.dumps(cfg))
        # Ask the tester to dump each reading, then check elapsed time below.
        result=subprocess.run(['cemu-autotester','-d',str(f)],cwd=d,capture_output=True,timeout=120)
        assert result.returncode==len(hashes),result.stderr[-200:]
        ticks={k:int.from_bytes(next(d.glob('failure_hash'+k+'_num*_dump.bin')).read_bytes(),'little')
               for k in hashes}
    print(ticks)
    for a,b in [('start','idle'),('idle','moving'),('live','later')]:
        # A sample can land between frames. Allow 250 ms either way.
        assert abs((ticks[b]-ticks[a])%3840-160)<=8,(a,b)
    assert ticks['paused']==ticks['still']
    assert 40<=(ticks['exit']-ticks['still'])%3840<=75
    print('Day clock passed for idle, motion, pause, resume and live menu.')

if __name__=='__main__':
    run()
