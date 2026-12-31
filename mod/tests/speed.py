"""speed.py <copy> <seconds>: the traveller's speed, m/s: highest over a quarter of a second, and where."""
import sys,time,math; sys.path.insert(0,'.')
from procmem import *
c=C(int(sys.argv[1])); T=time.time(); l=[]; best=(0,None)
while time.time()-T<float(sys.argv[2]):
    p=c.f(c.barn+0xc0,3); t=time.time(); l.append((t,p)); l=[x for x in l if t-x[0]<.3]
    if t-l[0][0]>.24:
        v=math.dist(p,l[0][1])/(t-l[0][0])
        if v>best[0] and v<120: best=(v,p)
    time.sleep(.01)
print('highest %.1f m/s at'%best[0],[round(x) for x in best[1]])
