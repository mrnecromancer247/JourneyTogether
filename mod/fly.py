"""fly.py <seconds> <x,y,z> [<x,y,z> ...] [copies=1,2,3,4] [near=8] [flat=1: height does not matter]: all travellers fly by stick and jump button through the points, everybody for himself; nobody is moved by script.
Learns from the real movement where the camera looks. Every 5 s: places, and the largest error between where the others show a traveller and where he is; at the end: worst errors, who was missing."""
import sys,time,struct,mmap,math; sys.path.insert(0,'.')
from procmem import *
opt=dict(a.split('=') for a in sys.argv[1:] if '=' in a); a=[x for x in sys.argv[1:] if '=' not in x]; dur=float(a[0]); W=[tuple(map(float,x.split(','))) for x in a[1:]]
A=[int(x) for x in opt.get('copies','1,2,3,4').split(',')]; near=float(opt.get('near','8')); c={n:C(n) for n in A}; ID=76561200079896577
log=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read()
sh={n:[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',log(n))[-1]] for n in A}
P=lambda n:c[n].f(c[n].barn+0xc0,3); level=lambda n:c[n].rd(c[n].g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_','')
def seen(n):
    "every figure copy n shows: places without names"
    r=[c[n].f(d+0x10,3) for d in sh[n] if c[n].rd(d-0x146f0+0xa2,1)[0]]; f=c[n].rd(c[n].barn+0xa2,3)
    return r+([c[n].f(c[n].barn+0x14700,3)] if f[0] and not f[2] else [])
m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad')
def pad(n,x=0,y=0,b=0): m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',b,0,0,int(x*32767),int(y*32767),0,0)
off={n:0. for n in A}; sing={n:0. for n in A}; low={n:(0.,0.) for n in A}; wp={n:0 for n in A}; old={n:P(n) for n in A}; ang={n:0. for n in A}; worst={}; gone={}; T=time.time(); nxt=0; L0=level(A[0])
try:
    while time.time()-T<dur and any(wp[n]<len(W) for n in A):
        if [level(n) for n in A]!=[L0]*len(A): print('level changed',[level(n) for n in A]); break
        for n in A:
            p=P(n)
            while wp[n]<len(W) and (math.hypot(p[0]-W[wp[n]][0],p[2]-W[wp[n]][2]) if 'flat' in opt else math.dist(p,W[wp[n]]))<near: wp[n]+=1; print('%3.0f s copy %d reached %s'%(time.time()-T,n,W[wp[n]-1]),flush=True)
            mx,mz=p[0]-old[n][0],p[2]-old[n][2]
            if math.hypot(mx,mz)>.25: e=math.atan2(-mx,mz)-ang[n]-off[n]; off[n]+=.4*math.atan2(math.sin(e),math.cos(e)); old[n]=p  # slow steps add up until they are long enough to tell a direction
            if wp[n]>=len(W): pad(n); continue
            X,Y,Z=W[wp[n]]; ang[n]=math.atan2(-(X-p[0]),Z-p[2])-off[n]; s=min(1,max(.3,math.hypot(X-p[0],Z-p[2])/6))
            up=Y>p[1]-1; t=time.time()-T
            if t-low[n][0]>4.5: # no height won although wanted: the scarf is empty; stand still, sing, get charged by the others
                if up and p[1]-low[n][1]<1 and t>3: sing[n]=t+1.8
                low[n]=(max(t,sing[n]),p[1])
            if t<sing[n]: pad(n,0,0,0x2000 if t%1<.4 else 0)
            else: pad(n,s*math.sin(ang[n]),s*math.cos(ang[n]),(0x1000 if up and t%1.3<1. else 0)|(0x2000 if (t+n)%4<.2 else 0))
        real={n:P(n) for n in A}; line=0
        for n in A:
            S=seen(n)
            if len(S)<len(A)-1: gone[n]=gone.get(n,0)+1
            for o in A:
                if o==n or not S: continue
                e=min(math.dist(real[o],q) for q in S)
                for _ in range(4): # Lend() in multi.cpp puts another traveller into the partner's place for parts of a millisecond: read again
                    if e<4: break
                    time.sleep(.002); r=P(o); e=min(math.dist(r,q) for q in seen(n))
                line=max(line,e); (e>8 and print('   !! %.1f s copy %d shows %d %.0f m off: real %s, shown nearest %s, pair %s'%(time.time()-T,n,o,e,[round(v) for v in real[o]],[round(v) for v in min(S,key=lambda q:math.dist(real[o],q))],[round(v) for v in c[n].f(c[n].barn+0x14700,3)]),flush=True)); worst[(n,o)]=max(worst.get((n,o),0),e)
        if time.time()-T>nxt: nxt+=5; print('%3.0f s'%(time.time()-T),' '.join('%d:%.0f,%.0f,%.0f>%d'%(n,*real[n],wp[n]) for n in A),'| shown wrong by at most %.1f m'%line,flush=True)
        time.sleep(.15)
finally: [pad(n) for n in A]
print('worst difference per pair (viewer, seen):',{k_:round(v,1) for k_,v in worst.items()},'| moments with somebody missing:',gone,'| points reached',wp)
