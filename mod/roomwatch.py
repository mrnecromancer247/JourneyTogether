"""roomwatch.py <seconds>: the game's own matchmaking in every running copy: +0x1c of its settings ("may greet"), room, join pending, busy, members, search on. Prints changes."""
import sys,time,struct; sys.path.insert(0,'.')
from procmem import *
G={}
for n in (1,2,3,4):
    try: G[n]=C(n); assert G[n].barn
    except Exception: G.pop(n,None)
old={}; t0=time.time()
while time.time()-t0<float(sys.argv[1]):
    for n,c in G.items():
        m=c.q(c.g+0x180); o=c.q(m+0x20); b=c.barn
        s=dict(greet=c.rd(o+0x1c,4).hex(),room=c.rd(m+0x41c,5).hex(),search=c.rd(m+0x11db4,2).hex(),count=struct.unpack('<i',c.rd(m+0x40,4))[0],barn=c.rd(b+0xa0,2).hex()+c.rd(b+0xa3,3).hex(),member=c.rd(m+0x47c,2).hex())
        if old.get(n)!=s: old[n]=s; print('%6.2f copy %d %s'%(time.time()-t0,n,s),flush=True)
    time.sleep(.002)
