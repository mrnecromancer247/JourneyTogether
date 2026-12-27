"""trek.py <seconds> <x,z | x,y,z> ... [copies=1,2,3,4] [near=5] [stuck=12]: all travellers WALK through the points by stick, everybody for himself; nobody is moved by script.
x,y,z = the height counts as wanted: jump while it is above. Whoever gains no ground jumps and steers aside; ends as soon as all are there, a level changes, or everybody still walking is stuck. The last points wait for nobody."""
import sys,time,struct,mmap,math,random; sys.path.insert(0,'.')
from procmem import *
opt=dict(a.split('=') for a in sys.argv[1:] if '=' in a); a=[x for x in sys.argv[1:] if '=' not in x]; dur=float(a[0])
W=[(p[0],p[1] if len(p)>2 else -999,p[-1]) for p in (tuple(map(float,x.split(','))) for x in a[1:])]
A=[int(x) for x in opt.get('copies','1,2,3,4').split(',')]; near=float(opt.get('near','5')); STUCK=float(opt.get('stuck','12')); c={n:C(n) for n in A}
P=lambda n:c[n].f(c[n].barn+0xc0,3); level=lambda n:c[n].rd(c[n].g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_','')
m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad')
def pad(n,x=0,y=0,b=0): m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',b,0,0,int(x*32767),int(y*32767),0,0)
off={n:0. for n in A}; ang={n:0. for n in A}; wp={n:0 for n in A}; old={n:P(n) for n in A}; best={n:(1e9,0.) for n in A}; side={n:(0.,0.) for n in A}; T=time.time(); nxt=0; L0={n:level(n) for n in A}; why='time is up'
try:
    while (t:=time.time()-T)<dur:
        if any(level(n)!=L0[n] for n in A): why='LEVEL CHANGED %s'%[level(n) for n in A]; break
        todo=[n for n in A if wp[n]<len(W)]
        if not todo: why='all there'; break
        if all(t-best[n][1]>STUCK for n in todo): why='STUCK %s'%todo; break
        for n in A:
            p=P(n)
            if wp[n]>=len(W): pad(n); continue
            X,Y,Z=W[wp[n]]; d=math.hypot(p[0]-X,p[2]-Z)
            if d<near and (Y<-900 or p[1]>Y-2): wp[n]+=1; best[n]=(1e9,t); continue
            if d<best[n][0]-1: best[n]=(d,t)
            mx,mz=p[0]-old[n][0],p[2]-old[n][2]
            if math.hypot(mx,mz)>.25: e=math.atan2(-mx,mz)-ang[n]-off[n]; off[n]+=.4*math.atan2(math.sin(e),math.cos(e)); old[n]=p
            idle=t-best[n][1]
            if idle>3 and t>side[n][1]: side[n]=(random.choice((-1,1))*random.uniform(.5,1.6),t+1.6) if random.random()<.6 else (0.,t+1)
            ang[n]=math.atan2(-(X-p[0]),Z-p[2])-off[n]+(side[n][0] if t<side[n][1] else 0); s=min(1,max(.35,d/5))
            jump=(Y>p[1]-1 or idle>3) and t%1.6<1.1
            pad(n,s*math.sin(ang[n]),s*math.cos(ang[n]),(0x1000 if jump else 0)|(0x2000 if (t+n)%4<.2 else 0))
        if t>nxt: nxt+=8; print('%3.0f s'%t,' '.join('%d:%.0f,%.0f,%.0f>%d'%(n,*P(n),wp[n]) for n in A),flush=True)
        time.sleep(.1)
finally: [pad(n) for n in A]
print('%.0f s: %s |'%(time.time()-T,why),' '.join('%d:%.0f,%.0f,%.0f>%d'%(n,*P(n),wp[n]) for n in A))
