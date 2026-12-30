import sys; sys.path.insert(0,'.')
from procmem import *; import collections
def strands(c):
    q=c.q(c.g+0x1b0)+0x10; b=c.rd(q,0x470*512) ; r=[]
    if len(b)<0x470*512 or not any(b): b=b''.join(c.rd(q+0x470*i,0x470) for i in range(512))
    for i in range(512):
        o=b[i*0x470:(i+1)*0x470]
        if o[0x460]: r.append((i,o[0x430],struct.unpack_from('<I',o,0x434)[0],[round(x,1) for x in struct.unpack_from('<3f',o,0x10)],round(struct.unpack_from('<f',o,0x74)[0],2)))
    return r
if __name__=='__main__':
    for n in (1,2,3,4):
        c=C(n); d=c.barn+0xb0; s=strands(c); print('copy',n,'scarf',struct.unpack('<2I',c.rd(d+0x68,8)),'symbols',len(s),'states',dict(collections.Counter(x[1] for x in s)),s[:4])
