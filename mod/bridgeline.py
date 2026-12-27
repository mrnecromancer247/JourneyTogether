"""bridgeline.py [copy] [min length]: the long pieces of cloth near the traveller of a copy (bridges, big flags) as a middle line of points x,y,z every ~4 m; read only."""
import sys,struct,math; sys.path.insert(0,'.')
from procmem import *
c=C(int(sys.argv[1]) if len(sys.argv)>1 else 1); lo=float(sys.argv[2]) if len(sys.argv)>2 else 12; cl=c.q(c.g+0x108); d=c.rd(cl+0x270080,0x300*0xe0); P=c.rd(cl+0x2a0080,0x60000)
for i in range(0x300):
    a,_,_,_,num=struct.unpack_from('<5I',d,i*0xe0+0x44); s,=struct.unpack_from('<I',d,i*0xe0+0x98)
    if not num or a+num>24576: continue
    q=struct.unpack_from('<%df'%(4*num),P,a*16); X=list(zip(q[0::4],q[1::4],q[2::4]))
    if any(v!=v or abs(v)>1e5 for p in X for v in p): continue
    e=[max(p[j] for p in X)-min(p[j] for p in X) for j in range(3)]
    if max(e)<lo: continue
    ax=e.index(max(e)); b={}
    for p in X: b.setdefault(int(p[ax]//4),[]).append(p)
    print('piece %d state %d points %d size %s'%(i,s,num,[round(v) for v in e])); print('   ',' '.join('%.0f,%.0f,%.0f'%tuple(sum(p[j] for p in v)/len(v) for j in range(3)) for _,v in sorted(b.items())))
