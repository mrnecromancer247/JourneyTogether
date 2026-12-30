"""sitslide.py <seconds> [now]: whoever moves over the ground while the pose shown is one of standing or sitting still (not walking, sliding, flying), on ANY screen, the own one too; with "now": the pose everybody shows at the moment."""
import sys,time,math,re,struct; sys.path.insert(0,'.')
from procmem import *
ID=76561200079896576; G={n:C(n) for n in(1,2,3,4)}
def who(n):
    t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); c=G[n]; sl=[int(v,16) for v in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]; W={n:('me',0,0)}
    p=re.findall(r'game link goes to (\d+)',t)
    for i in range(3):
        m=re.findall(r'slot %d (?:for (\d+)|released)'%i,t)
        if m and m[-1]: W[int(m[-1])-ID]=('slot%d'%i,sl[i],sl[i]-0x146f0+0xa2)
    if p: W[int(p[-1])-ID]=('partner',1,0)
    return W
def pose(c,d):
    m=c.rd(d+0xa390+0x64a8,0x280) # one-off movements lie over the base ones: sitting is one of them
    for i in range(16):
        if m[i*0x28+0x25]:
            a=c.rd(struct.unpack_from('<Q',m,i*0x28)[0]+0x28,24).split(b'\0')[0].decode('latin1')
            if a in('Med','ReadyToMed'): return [(1,a)]
    m=c.rd(d+0xa390+0x298,196*64); L=[]
    for i in range(196):
        w=struct.unpack_from('<f',m,i*64+8)[0]
        if .05<w<2: L.append((w,m[i*64+0x28:i*64+0x40].split(b'\0')[0].decode('latin1')))
    L=[x for x in L if not x[1].startswith('Add')]; return sorted(L,reverse=True)[:3]
WH={n:who(n) for n in G}; last={}; run={}; out=[]; t0=time.time(); seenp={}
def addr(c,k): return c.barn+0xb0 if k[0]=='me' else c.barn+0x146f0 if k[0]=='partner' else k[1]
still=re.compile('Idle|Sit|Med|Hold|Stand|Rest|Look')
while time.time()-t0<float(sys.argv[1]):
    for n,c in G.items():
        b=c.q(c.g+0x1e0)
        if not b: continue
        c.barn=b
        for o,k in WH[n].items():
            if k[0]!='me' and not c.rd(b+0xa2 if k[0]=='partner' else k[2],1)[0]: last.pop((n,o),None); continue
            d=addr(c,k); p=c.f(d+0x10,3); now=time.time(); q=last.get((n,o))
            if q and now-q[1]<.1: continue
            last[n,o]=(p,now)
            if not q or 'now' in sys.argv: 
                if 'now' in sys.argv: seenp[n,o]=pose(c,d)
                continue
            v=math.hypot(p[0]-q[0][0],p[2]-q[0][2])/(now-q[1]); P=pose(c,d); s=sum(w for w,a in P if still.search(a))
            if .5<v<14 and s>.6: run.setdefault((n,o),[]).append((now-t0,v,P[0][1]))
            elif (n,o) in run: out.append(((n,o),run.pop((n,o))))
    time.sleep(.005)
out+=list(run.items())
for (n,o),r in sorted(out):
    if len(r)>2: print('SLIDES: traveller %d on screen %d (%s) from %.1f s for %.1f s, up to %.1f m/s, pose %s'%(o,n,WH[n][o][0],r[0][0],r[-1][0]-r[0][0],max(x[1] for x in r),sorted({x[2] for x in r})))
if 'now' in sys.argv:
    for (n,o),P in sorted(seenp.items()): print('screen %d traveller %d: %s'%(n,o,' '.join('%s %.2f'%(a,w) for w,a in P)))
else: print('pieces of sliding:',sum(len(r)>2 for _,r in out))
