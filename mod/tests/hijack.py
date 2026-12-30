"""hijack.py <seconds>: when the level takes the game's partner over (barn+0xa4) and lets it go, per copy, with places."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
cs=[C(n) for n in (1,2,3,4)]; last={}; t0=time.time()
while time.time()-t0<float(sys.argv[1]):
    for i,c in enumerate(cs,1):
        v=c.rd(c.barn+0xa2,3).hex()
        v=v[-2:]
        if last.get(i)!=v: last[i]=v; print('%5.1f s copy %d taken %s me %s partner %s'%(time.time()-t0,i,v,[round(x) for x in c.f(c.barn+0xc0,3)],[round(x) for x in c.f(c.barn+0x14700,3)]),flush=True)
    if len(sys.argv)>2 and len(last)==4 and set(last.values())=={'00'}: break # hijack.py <sec> free: end when all are free
    time.sleep(.05)
