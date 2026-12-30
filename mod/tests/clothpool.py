"""clothpool.py [snapshots]: the common store of cloth points in every running copy. Each copy is held still for some milliseconds, so that the picture is whole.
How full it is, whether two live pieces share points, points that are not numbers, pieces crumpled to a few centimetres."""
import sys,time,struct; sys.path.insert(0,'.')
from procmem import *
nt=ctypes.WinDLL('ntdll'); K=int(sys.argv[1]) if len(sys.argv)>1 else 10; res={}
for r in range(K):
    for n in (1,2,3,4):
        try: c=C(n); cl=c.q(c.g+0x108)
        except Exception: continue
        h=k.OpenProcess(0x0C10,False,int(open(R+'pid%d'%n).read()))
        if not h: continue
        h=ctypes.c_void_p(h); nt.NtSuspendProcess(h)
        try: d=c.rd(cl+0x270080,0x300*0xe0); P=c.rd(cl+0x2a0080,0x60000)
        finally: nt.NtResumeProcess(h)
        L=[]; st={}; bad=0; small=[]
        for i in range(0x300):
            a,_,_,_,num=struct.unpack_from('<5I',d,i*0xe0+0x44); s,=struct.unpack_from('<I',d,i*0xe0+0x98); st[s]=st.get(s,0)+1
            if num and s==1 and a+num<=24576:
                L.append((a,a+num,i,s)); q=struct.unpack_from('<%df'%(4*num),P,a*16); X=[q[0::4],q[1::4],q[2::4]]
                if any(v!=v or abs(v)>1e6 for x in X for v in x): bad+=1
                else:
                    e=max(max(x)-min(x) for x in X)
                    if e<.15: small.append((i,num,round(e,3)))
        L.sort(); ov=[(x[2:],y[2:],x[1]-y[0]) for x,y in zip(L,L[1:]) if y[0]<x[1]]
        v=res.setdefault(n,dict(top=0,ov=[],bad=0,small=[],st=None)); v['top']=max(v['top'],max((x[1] for x in L),default=0)); v['bad']=max(v['bad'],bad); v['st']=st
        if ov: v['ov'].append((len(ov),ov[:3]))
        if small: v['small'].append(small[:5])
    time.sleep(.13)
for n,v in res.items(): print('copy %d: highest point %d of 24576, states %s, snapshots with shared points %d of %d %s, pieces with non-numbers %d, crumpled %s'%(n,v['top'],v['st'],len(v['ov']),K,v['ov'][:2],v['bad'],v['small'][:2]))
