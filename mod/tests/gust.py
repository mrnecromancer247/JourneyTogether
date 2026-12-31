"""gust.py <seconds> [copy]: a traveller caught by the storm: place and animations as their own copy has them and as every other screen shows them, with the wind's strength; a line per change of animation, and the speed."""
import sys,time,re,struct,math; sys.path.insert(0,'.')
from procmem import *
src=open('sitslide.py',encoding='utf8').read(); G={}
for n in(1,2,3,4):
    try: c=C(n); assert c.barn; G[n]=c
    except Exception: pass
ID=76561200079896576; exec(src[src.index('def who'):src.index('WH=')])
W={n:who(n) for n in G}; print({n:{q:k[0] for q,k in w.items()} for n,w in W.items()})
def at(n,q): c=G[n]; k=W[n].get(q); return None if not k else c.barn+0xb0 if k[0]=='me' else c.barn+0x146f0 if k[0]=='partner' else k[1]
T=time.time(); old={}; top={}; way={}; gap={}
while (t:=time.time()-T)<float(sys.argv[1]):
    for q in ([int(sys.argv[2])] if len(sys.argv)>2 else G):
        real=G[q].f(at(q,q)+0x10,3)
        for n in G:
            a=at(n,q)
            if not a: continue
            c=G[n]; p=pose(c,a); s=' + '.join('%s'%x[1] for x in p[:4]); x=c.f(a+0x10,3); gap[q,n]=max(gap.get((q,n),0),math.dist(x,real) if math.dist(x,real)<50 else 0)
            if old.get((q,n))!=s: old[q,n]=s; print('%5.2f traveller %d on screen %d (%s) at %.1f %.1f: %s'%(t,q,n,W[n][q][0],x[0],x[2],s))
    time.sleep(.01)
print('largest distance from the true place',{'%d on %d'%k_:round(v,2) for k_,v in gap.items() if k_[0]!=k_[1]})
