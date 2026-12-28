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
    for w in [32,40,80,160]:
        delta=(t*2+w//2)//w
        rise=w*3//8*delta
        z=math.hypot(24576,rise)*norm+1
        maxdir=math.hypot(z,w//2*delta)*norm+1+w//4
        peak=math.ceil(maxdir/256+0.5)
        assert peak<=(156 if fov<=90 else 232),(fov,w,peak)
        # xz divided by two with floor, so allow one extra direction unit.
        index=0 if fov<=90 else 1 if fov<=107 else 2
        depth=[36,30,24][index]
        reach=(math.floor(maxdir/256+.5)+1)*depth/96
        assert reach<=60,(fov,w,reach)
        peaks[index]=max(peaks[index],reach)
print(norm,peak,peaks)

# Match render_core.asm and the maximum 14-block visibility limit.
# Crossing times increase with the distance to the first boundary.
# The most crossings occur at frac=0 (negative) or 255 (positive).
for direction in range(-232,233):
    if not direction:
        continue
    d=abs(direction)
    delta=(262144+d//2)//d
    first=0 if direction<0 else delta-((delta*255+128)>>8)
    t=first
    steps=0
    while t<262144*14//96 and steps<14:
        steps+=1
        t+=delta
    index=(256+direction)>>5
    reach=[14]*6+[10,5,5,10]+[14]*6
    assert steps<=reach[index],(direction,index,steps)
print("All 465 direction entries fit the ceiling rectangles.")

# The sign of the first crossing affects rounding. Check both directions
# and every sub-cell eye fraction, including exact threshold ties.
reach=[2,4,6,9,11,13,14,14]
for d in range(1,233):
    step=(262144+d//2)//d
    for f in range(256):
        t=(step*f+128)//256
        for first in (t,step-t):
            if d<=156:
                assert (8191-first)//step+1<=5,(d,first)
            k=(16383-first)//step+1
            end=min(14,(262144*14//96-1-first)//step+1)
            assert k>7 or end<=reach[k],(d,f,k,end)
intervals=[(int(a),int(b)) for a,b in re.findall(
    r'^    interval (-?\d+),(-?\d+)',Path('src/skyline.asm').read_text(),re.M)]
assert intervals==[(-reach[i],-i) for i in range(7,0,-1)]+[(-2,2)]+[(i,reach[i]) for i in range(1,8)]
print("All tail rectangles cover their remaining paths.")

# Pitched views project a monotone interval onto each horizontal axis.
# Check both endpoints under rounding, then check the cache update as
# a series of turns, altitude changes, FOV changes and fractional moves.
from random import Random
rng=Random(84)
nums_t=nums("tangent")
for axis in range(2):
    cached=None
    valid=set()
    for j in range(20000):
        w=rng.choice([32,40,80,160])
        yaw=rng.randrange(360)
        pitch=rng.randrange(360)
        t=nums_t[rng.randrange(61)]
        delta=(2*t+w//2)//w
        sp,cp=trig[pitch],trig[(pitch+90)%360]
        sy,cy=trig[yaw],trig[(yaw+90)%360]
        slope,step=(sy,q10(delta,cy)) if not axis else (cy,-q10(delta,sy))
        side=abs(step)*(w//2)
        rise=(w*3//8)*delta
        extent=q10(rise,abs(sp))
        a=abs(q10(cp*24,slope))
        radius=side+q10(extent,abs(slope))+3
        low=max(1,(a-radius+128)>>8)
        high=min(232,max(1,(a+radius+128)>>8))
        if j%13==0:
            cached=None
            valid.clear()
        l,h=low,high
        if cached:
            u,v=cached
            if l>=u and h<=v:
                l,h=1,0
            elif u<=l<=v+1:
                l,cached=v+1,(u,h)
            elif u-1<=h<=v:
                h,cached=u-1,(l,v)
            else:
                cached=l,h
        else:
            cached=l,h
        valid.update(range(l,h+1))
        assert set(range(low,high+1))<=valid
        for edge in (-rise,rise):
            center=q10(cp*24-q10(edge,sp),slope)
            assert low==1 or abs(center)-side>=low*256-127
            assert abs(center)+side+128<(high+1)*256
print("View bounds and cached direction intervals passed 40,000 trials.")
