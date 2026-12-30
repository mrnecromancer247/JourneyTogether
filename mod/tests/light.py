"""light.py <level> <timeline> <zone element>: is the altar lit in each copy: its timeline's flags and time, and the zone's hull switched on (+0x80)."""
import sys,gzip; sys.path.insert(0,'.')
from procmem import *; from els import *
lv,tl,z=sys.argv[1:4]; t=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TimelineInstances.lua.gz'%lv,'rb').read()).decode('latin1')
m=re.search(r'ObjectName = "(\w+)"\s*, GardenerName = "[^"]*\b%s"'%tl,t); I={m[1]:(tl,'')} if m else {}
Z={i:v for i,v in ids(lv,'EventFromRegion').items() if v[0]==z}
if '-v' in sys.argv: print(re.sub(r'\s+',' ',t[m.start():m.start()+1500]))
for n in (1,2,3,4):
    c=C(n); p=ptrs(n,{**I,**Z}); a=p.get(m[1]) if m else None; b=[p[i] for i in Z if i in p][0]; l=c.q(b+0x48); h=c.q(c.q(l+8))
    print('copy',n,'zone may start',c.rd(b+0xa,1)[0],'hull on',struct.unpack('<I',c.rd(h+0x80,4))[0],'timeline',c.rd(a+8,4).hex(' ') if a else '-',[round(x,2) for x in struct.unpack('<14f',c.rd(a+0x40,56))] if a else '')
