# pairs.py <level>...: load levels in turn; go on as soon as both pairs are whole, at most 16 s each; print half-made pairs. One process, so it is quick.
import sys,time,subprocess; sys.path[:0]=['.']
from procmem import *
def st(n):
    try: c=C(n); b=c.barn; return c.rd(b+0xa2,1)[0]==1,struct.unpack('<i',c.rd(b+0x14,4))[0],[round(x) for x in c.f(b+0x14700,3)]
    except Exception: return False,-1,[]
NUM=dict(Barrens=1,Desert=2,Cave=4) # others: only that all four are on one level and it is not the one before
was=st(1)[1]
for l in sys.argv[1:]:
    for p in [subprocess.Popen(['sh','lua.sh',str(n),"game:QueueLevel([[Level_%s]],true,true)"%l]) for n in (1,2,3,4)]: p.wait()
    t=time.time(); time.sleep(5); ok=0
    while time.time()-t<16 and ok<4: s=[st(n) for n in (1,2,3,4)]; ok=ok+1 if all(x[0] and x[2]!=[10,0,10] for x in s) and len({x[1] for x in s})==1 and s[0][1]!=was and s[0][1]==NUM.get(l,s[0][1]) and s[0][1]>=0 else 0; time.sleep(.3)
    print('%-8s %4.1f s %s'%(l,time.time()-t,'both pairs whole' if ok>=4 else 'NOT WHOLE %s'%[(x[0],x[2]) for x in s],) + ' levels %s'%[x[1] for x in s],flush=True); was=s[0][1]
