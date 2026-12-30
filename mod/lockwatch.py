"""lockwatch.py <seconds>: for the partner on copies 1 and 3: locked movements (+0x999a, +0x9998 of the animation barn), "was sitting" here and as received, received movement, queue length, what plays. Prints changes."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
G={n:C(n) for n in(1,3)}; old={}; t0=time.time()
def name(c,p):
    try: return c.rd(p+0x28,24).split(b'\0')[0].decode('latin1')
    except Exception: return '?'
while time.time()-t0<float(sys.argv[1]):
    for n,c in G.items():
        b=c.barn; d=b+0x146f0; a=d+0xa390; m=c.rd(a+0x64a8,0x280)
        s=('lock',c.rd(a+0x999a,1)[0],'9998',c.rd(a+0x9998,1)[0],'was',c.rd(d+0x56,1)[0],'gotwas',c.rd(b+0x28d20+0x56,1)[0],'num',hex(struct.unpack('<I',c.rd(b+0x28d98,4))[0]>>16),'queue',struct.unpack('<I',c.rd(a+0x6734,4))[0],[name(c,struct.unpack_from('<Q',m,i*0x28)[0]) for i in range(16) if m[i*0x28+0x25]])
        if old.get(n)!=s: old[n]=s; print('%.2f copy %d'%(time.time()-t0,n),*s,flush=True)
    time.sleep(.004)
