"""Capture MCRAY3 on the cabin walk with CEdev's CEmu autotester.
Run beside bin/ after compiling a separate copy with -DCAPTURE.
"""
import base64, json, re, struct, subprocess, tempfile, sys, zlib
from pathlib import Path
root=Path(__file__).resolve().parent
rom=Path(sys.argv[1]).resolve()
libs=Path(sys.argv[2]).resolve()
tester=sys.argv[3] if len(sys.argv)>3 else 'cemu-autotester'
symbols=dict(re.findall(r'^_(\w+)\s+= ([A-F0-9]+)',(root/'bin/MCRAY3.map').read_text(),re.M))
def capture():
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp)
        sequence=['action|launch','delay|4100']
        hashes={}
        def dump(key,start,size):
            hashes[key]=dict(description=key,start=start,size=size,expected_CRCs=['00000000'])
            sequence.append('hash|'+key)
        dump('pal','lcdPalette','lcdPalette_size')
        for i in range(20):
            if i:sequence.extend(['hold|enter','delay|40','release|enter','delay|'+'300'])
            dump('page'+str(i),'0xE30010',4)
            dump('image'+str(i),'vram_start' if i%2 else 'vram2_start','vram_8_size')
        dump('stats','0x'+symbols['ticks'],80)
        dump('aim','0x'+symbols['targets'],80)
        dump('count','0x'+symbols['captured'],1)
        cfg=dict(rom=rom.as_posix(),transfer_files=[libs.as_posix(),(root/'bin/MCRAY3.8xp').as_posix()],target=dict(name='MCRAY3',isASM=True),delay_after_step=11,sequence=sequence,hashes=hashes)
        file=d/'capture.json'
        file.write_text(json.dumps(cfg))
        # A zero CRC requests raw dumps in debug mode. Verify every page and pose.
        run=subprocess.run([tester,'-d',str(file)],cwd=d,stdout=subprocess.PIPE,stderr=subprocess.STDOUT,timeout=60)
        def read(key):
            found=list(d.glob('failure_hash'+key+'_num*_dump.bin'))
            if not found:raise RuntimeError(run.stdout[-650:])
            return found[0].read_bytes()
        assert read('count')==bytes([20]),(read('count'),run.stdout[-600:])
        frames=[]
        for i in range(20):
            assert read('page'+str(i))==struct.pack('<I',0xd40000 if i%2 else 0xd52c00),i
            frames.append(read('image'+str(i)))
        ticks=struct.unpack('<20I',read('stats'))
        assert min(ticks)>0 and len(set(frames))==20 and all(len(f)==76800 for f in frames)
        print(round(655360/sum(ticks),3),'FPS',round(sum(ticks)/655.36,2),'ms/frame',flush=True)
        return dict(ticks=ticks,aim=read('aim').hex(),pal=read('pal').hex(),pixels=base64.b64encode(zlib.compress(b''.join(frames),9)).decode())
(root/'captures.json').write_text(json.dumps(capture()))
