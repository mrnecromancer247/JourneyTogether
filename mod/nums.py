"""nums.py <copy> <event numbers>...: which level element a networked event number belongs to (element +0x10)."""
import sys; sys.path.insert(0,'.')
from procmem import *
c=C(int(sys.argv[1])); l=c.q(c.g+0x258); m=struct.unpack('<I',c.rd(l+0x4008,4))[0]
for e in sys.argv[2:]:
    o=c.q(l+8+8*int(e)); print(e,hex(o),hex(c.q(o)-0x140000000),c.rd(o,0x30).hex(' ',8))
