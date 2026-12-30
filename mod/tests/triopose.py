"""triopose.py: for a party of 1-4 copies: pose of everybody on every screen, distance between where a friend is seen and where they are, robe colours by the log."""
import sys,os,re,struct,math; sys.path.insert(0,'.')
from procmem import *
ID=76561200079896576; G={}
for n in (1,2,3,4):
    try: G[n]=C(n); assert G[n].barn
    except Exception: G.pop(n,None)
src=open('sitslide.py',encoding='utf8').read(); exec(src[src.index('def who'):src.index('WH=')])
for n,c in G.items():
    o=[]
    for q,k in sorted(who(n).items()):
        d=c.barn+0xb0 if k[0]=='me' else c.barn+0x146f0 if k[0]=='partner' else k[1]
        if q not in G: o.append('%d %s GONE BUT KEPT'%(q,k[0])); continue
        shown=1 if k[0]=='me' else c.rd(c.barn+0xa2,1)[0] if k[0]=='partner' else 1
        e=math.dist(c.f(d+0x10,3),G[q].f(G[q].barn+0xb0+0x10,3)); p=pose(c,d); o.append('%d(%s) %s off %.1f%s'%(q,k[0],p[0][1] if p else '-',e,'' if shown else ' NOT SHOWN'))
    print('screen %d, level %d: %s'%(n,struct.unpack('<i',c.rd(c.barn+0x14,4))[0],' | '.join(o)))
