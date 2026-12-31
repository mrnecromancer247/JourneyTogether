"""flat.py [seconds]: places taken in the game's table of flat sounds (32, game+0x150 +0x40030; music goes there) in every running copy: most at once, and which."""
import sys,time,struct; sys.path.insert(0,'.')
from procmem import *
G={}
for n in(1,2,3,4):
    try: c=C(n); assert c.barn; G[n]=c
    except Exception: pass
T=time.time(); top={n:(0,[]) for n in G}
while time.time()-T<float(sys.argv[1] if len(sys.argv)>1 else 3):
    for n,c in G.items():
        s=struct.unpack('<Q',c.rd(c.g+0x150,8))[0]; b=c.rd(s+0x40030,0x200); u=[i for i in range(32) if struct.unpack_from('<I',b,i*16)[0]]
        if len(u)>top[n][0]: top[n]=(len(u),b.hex())
    time.sleep(.02)
for n in G: print('copy',n,'flat sounds at most',top[n][0],'of 32',str(top[n][1])[:96])
