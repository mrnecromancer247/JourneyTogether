# fields that live in the game's partner but stand still in the extras (and the other way round), dude object and cloth pieces
import sys,time,subprocess; sys.path.insert(0,'.')
from procmem import *
import numpy as np
cp=int(sys.argv[1]) if len(sys.argv)>1 else 1; c=C(cp); cl=c.q(c.g+0x108); t=open(R+'journey%d.log'%cp,encoding='utf8',errors='replace').read(); sl=[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]
N=0x14640; pa=c.barn+0x146f0; use=[s for s in sl if c.rd(s+0x9b38+0x10,8)!=b'\0'*8]; print('extras in use',len(use))
def piece(d):
    g=c.q(d+0x9b40); n=struct.unpack('<I',c.rd(g+0x91b0,4))[0] if g else 0; r={}
    for j in range(min(n,8)):
        p=c.q(g+j*32); p=c.q(p+0x10) if p else 0; p=c.q(p+0x18) if p else 0
        if p: r[struct.unpack('<i',c.rd(p+0xc94,4))[0]]=p
    return r
who=[pa]+use; H=[[] for _ in who]; P=[{4:[],5:[]} for _ in who]
act=subprocess.Popen(['bash','-c','for i in 1 2; do python pad.py 1,2,3,4 NONE 2.5 .5 .8; python pad.py 1,2,3,4 B .8; python pad.py 1,2,3,4 A 1 0 .8; python pad.py 1,2,3,4 NONE 1; done'])
for k_ in range(70):
    for i,d in enumerate(who):
        H[i].append(np.frombuffer(c.rd(d,N),'<u4'))
        for e,p in piece(d).items(): 
            if e in P[i]: P[i][e].append(np.frombuffer(c.rd(p,0xd00),'<u4'))
    time.sleep(.17)
def diff(name,A):
    A=[np.array(a) for a in A]; ch=[(a[1:]!=a[:-1]).any(0) for a in A]; dead=ch[0]&~np.any(ch[1:],0); alive=~ch[0]&np.all(ch[1:],0)
    const=~ch[0]&~np.any(ch[1:],0)&np.all([a[0]!=A[0][0] for a in A[1:]],0)&(np.all([a[0]==A[1][0] for a in A[1:]],0))
    f=lambda v: '%.3g'%np.array([v],'<u4').view('<f4')[0] if 0x30000000<(v&0x7fffffff)<0x50000000 else hex(v)
    for lab,m in(('only partner moves',dead),('only extras move',alive),('steady but other',const)):
        ix=np.flatnonzero(m); print('==',name,lab,len(ix))
        for i in ix[:45]: print('  +%05x partner %s | extras %s'%(i*4,[f(int(x)) for x in np.unique(A[0][:,i])[:4]],[f(int(a[-1,i])) for a in A[1:]]))
diff('traveller',H); diff('robe',[x[4] for x in P]); diff('scarf',[x[5] for x in P])
