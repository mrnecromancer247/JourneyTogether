"""songreach.py <seconds> ["<net>"]: all four walk about, sing together every 2.6 s. For every round: how many songs each copy got (mine, others'), and the peak glow (dude +0x144c)
of every traveller on every screen with their distance to the nearest other one at that moment. Prints rounds where a song is missing or a glow is not seen by all alike."""
import re,sys,time,subprocess,math,random,struct; sys.path.insert(0,'.')
from procmem import *
import runpy
ID=76561200079896576; G={n:C(n) for n in(1,2,3,4)}
src=open('net.py',encoding='utf8').read(); exec(src[src.index('def who'):src.index('def home')])
if len(sys.argv)>2: open(R+'net.txt','w').write(sys.argv[2]); time.sleep(1.5)
W=who(); HOME=G[1].f(G[1].barn+0xc0,3); random.seed(int(time.time()))
pad=lambda *a:subprocess.Popen([sys.executable,'pad.py',*map(str,a)],stdout=subprocess.DEVNULL)
P8=lambda c,a:struct.unpack('<Q',c.rd(a,8))[0]
SB={n:P8(c,c.g+0x1b8) for n,c in G.items()}
def songs(c,b):
    m=c.rd(b+0x10,0x700); r=[]
    for i in range(16):
        s=m[i*0x70:]
        if s[0x58]: r.append((struct.unpack_from('<I',s,0x40)[0],s[0x3c],s[0x3d],round(struct.unpack_from('<f',s,0x30)[0],1),tuple(round(v,1) for v in struct.unpack_from('<3f',s))))
    return r
FAR=[float(v) for v in sys.argv[3].split(",")] if len(sys.argv)>3 else []; allsung=allheard=0; t0=time.time(); k=bad=0
while time.time()-t0<float(sys.argv[1]):
    far=FAR[k%len(FAR)] if FAR else 0
    if k%8==0 or FAR: [p.wait() for p in [subprocess.Popen([sys.executable,'put.py',str(n),*map(str,(HOME[0]+(n%2)*.8+(far if n==4 else 0),HOME[1]+(1.5 if far and n==4 else 0),HOME[2]+(n//2)*.8)),'.3'],stdout=subprocess.DEVNULL) for n in G]]; time.sleep(.8)
    k+=1; seen0={n:{s[0] for s in songs(c,SB[n])} for n,c in G.items()}; got={n:{} for n in G}; peak={}; a=random.random()*6.28; push=0 if FAR else 1
    ps=[pad(n,'B',1.1,round(push*math.cos(a),2),round(push*math.sin(a),2)) for n in G]; t=time.time()
    while time.time()-t<2.4:
        for n,c in G.items():
            for s in songs(c,SB[n]):
                if s[0] not in seen0[n]: o=got[n].get(s[0]); got[n][s[0]]=('me' if s[1] else 'friend' if s[2] else 'none',max(s[3],o[1] if o else 0),round(time.time()-t,2) if not o else o[2])
            for o in G:
                d=c.barn+0xb0 if o==n else W.get((n,o))
                if d:
                    g=c.f(d+0x144c,1)[0]
                    if g>peak.get((n,o),(-1,))[0]:
                        x=c.f(d+0x10,3); near=min(math.dist(x,c.f((c.barn+0xb0 if q==n else W[n,q])+0x10,3)) for q in G if q!=o and (q==n or (n,q) in W)); peak[n,o]=(round(g,2),round(near,1))
        time.sleep(.015)
    [p.wait() for p in ps]; m={n:sum(v[0]=='me' for v in got[n].values()) for n in G}; f={n:sum(v[0]=='friend' for v in got[n].values()) for n in G}; tot=sum(m.values())
    allsung+=tot; allheard+=sum(f.values())
    if FAR: print('far %4.1f: sung %d heard %d radius %s | glow of 4 by screen %s'%(far,tot,sum(f.values()),sorted({v[1] for v in got[1].values()}),{n:peak[n,4] for n in G}),flush=True)
    miss=[n for n in G if f[n]!=tot-m[n]]; dark=[o for o in G if len({peak[n,o][0]>.3 for n in G if (n,o) in peak})>1]
    if miss or dark:
        bad+=1; print('round %d: sung %s, friends heard %s %s'%(k,list(m.values()),list(f.values()),'SONG MISSING on %s'%miss if miss else ''))
        for o in dark: print('   glow of %d by screen (peak, distance to nearest): %s'%(o,{n:peak[n,o] for n in G}))
        if miss: print('   ',got)
        sys.stdout.flush()
print('rounds %d, bad %d, songs sung %d, heard by friends %d (should be %d)'%(k,bad,allsung,allheard,3*allsung))
