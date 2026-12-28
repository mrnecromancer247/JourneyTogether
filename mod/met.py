"""met.py: the game's list of companions (end screen "Companions Met Along The Way") in every running test copy: name, seconds together, sign, Steam id."""
import sys; sys.path.insert(0,'.')
from procmem import *
sys.stdout.reconfigure(encoding='utf8')
for n in (1,2,3,4):
    try: c=C(n)
    except OSError: continue
    t=c.q(c.g+0x180)+0x11f60; k=struct.unpack('<I',c.rd(t+0x600,4))[0]; s=lambda b:b.split(b'\0')[0].decode('utf8','replace')
    print('copy',n,'pair with',s(c.rd(c.q(c.g+0x180)+0x11d64,32)) or '-','| met',k,[(s(e),round(struct.unpack_from('<f',e,0x34)[0]),struct.unpack_from('<I',e,0x38)[0],struct.unpack('<Q',c.rd(t+0x418+i*32,8))[0]) for i in range(min(k,16)) for e in [c.rd(t+0x40+i*0x3c,0x3c)]])
