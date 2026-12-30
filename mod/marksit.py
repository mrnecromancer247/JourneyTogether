"""marksit.py <seconds>: every change of "was sitting" (dude +0x56), +0x57 and +0x81 for me (own), the partner and what was received for the partner (copy of the state at barn+0x28d20), copies 1 and 2, with the movements playing."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
G={n:C(n) for n in(1,2)}; old={}; t0=time.time()
while time.time()-t0<float(sys.argv[1]):
    for n,c in G.items():
        b=c.barn
        for w,d in(('me',b+0xb0),('p',b+0x146f0),('got',b+0x28d20)):
            x=c.rd(d,0x90); s=(x[0x56],x[0x57],x[0x81],'num %x'%struct.unpack_from('<I',x,0x78)[0])
            if w!='got':
                m=c.rd(d+0xa390+0x64a8,0x280); s+=(sum(m[i*0x28+0x25]!=0 for i in range(16)),c.rd(d+0x1ffe,1)[0],round(c.f(d+0x1e50)[0],2)>0)
            s+=(c.rd(b+0xa2,3).hex(),)
            if old.get((n,w))!=s: old[n,w]=s; print('%.3f copy %d %-3s was %d still %d paused %d %s'%(time.time()-t0,n,w,s[0],s[1],s[2],s[3:]))
    time.sleep(.001)
