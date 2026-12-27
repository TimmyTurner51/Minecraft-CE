from pathlib import Path
import re,math
s=Path('src/render.c').read_text()
def nums(key):
    return list(map(int,re.search(key+r"\[\d+\]=\{([^}]+)\}",s)[1].split(",")))
quarter=nums('quarter')
trig=quarter+quarter[-2:0:-1]
trig+= [-x for x in trig]
trig+=[0]
def q10(a,b):return (a*b+512)>>10
# For any pitch, ||(y,z)|| is bounded by max magnitude of a rotated
# vector plus half a unit rounding on each axis. Apply the yaw bound
# to z and right, then account for separate step rounding across width.
norm=max(math.hypot(trig[i],trig[(i+90)%360])/1024 for i in range(360))
peaks=[0]*3
for fov,t in enumerate(nums("tangent"),60):
    for w in [40,80,160]:
        delta=(t*2+w//2)//w
        rise=w*3//8*delta
        z=math.hypot(24576,rise)*norm+1
        maxdir=math.hypot(z,w//2*delta)*norm+1+w//4
        peak=math.ceil(maxdir/256+0.5)
        assert peak<=232,(fov,w,peak)
        # xz divided by two with floor, so allow one extra direction unit.
        index=0 if fov<=90 else 1 if fov<=107 else 2
        depth=[36,30,24][index]
        reach=(math.floor(maxdir/256+.5)+1)*depth/96
        assert reach<=60,(fov,w,reach)
        peaks[index]=max(peaks[index],reach)
print(norm,peak,peaks)
