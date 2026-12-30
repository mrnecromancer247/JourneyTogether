"""stride.py [seconds] [lx ly]: all copies walk; for each figure on each screen: the body's place (world), the skeleton (balls against the body) and the robe (against the body), every frame.
jerk = median size of the change of movement between two frames, and its 99th percentile, in mm. A friend's figure must be about as even as one's own."""
import sys,time,struct,threading,subprocess,os
import numpy as np
from procmem import *
from jerk import piece
T=float(sys.argv[1]) if len(sys.argv)>1 else 6; ST=sys.argv[2:4] or ['.5','1']; L=[n for n in (1,2,3,4) if os.path.exists(R+'pid%d'%n)]
def run(n,out):
    c=C(n); cl=c.q(c.g+0x108); who={'me':(c.barn+0xb0,2)}; t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); m=re.findall(r'players created: (\w+) (\w+) (\w+)',t)
    if c.rd(c.barn+0xa2,1)!=b'\0': who['game friend']=(c.barn+0x146f0,4)
    for i,d in enumerate([int(x,16) for x in m[-1]] if m else []):
        if (re.findall(r'slot %d (released|appears|disappears)'%i,t) or [''])[-1]=='appears': who['friend%d'%i]=(d,4)
    I={}
    for k_,(d,e) in who.items(): g=c.q(d+0x9b48); no=struct.unpack('<H',c.rd(g+0x1b0,2))[0] if g else 0; I[k_]=(piece(c,cl,d,e),[c.q(g+i*8) for i in range(24)] if g else [])
    F={k_:([],[],[]) for k_ in who}; last=None; end=time.time()+T; ft=[]
    while time.time()<end:
        f=c.rd(c.b+0x3c94294,4)
        if f==last: time.sleep(.0004); continue
        last=f; ft.append(time.perf_counter()); time.sleep(.006)
        for k_,(d,e) in who.items():
            p=np.array(c.f(d+0x10,3)); pc,nodes=I[k_]; F[k_][0].append(p)
            if nodes: b=d+0x9b38; F[k_][1].append(np.array(c.f(d+0x20,3)+c.f(d+0x30,1)))
            if pc: a,m=pc; F[k_][2].append(np.frombuffer(c.rd(cl+0x2a0080+a*16,16*m),'<f4').reshape(-1,4)[:,:3]-p)
    out[n]=(F,ft)
if __name__=='__main__':
    out={}; w=subprocess.Popen([sys.executable,'pad.py',','.join(map(str,L)),'NONE',str(T+1.6),*ST]); time.sleep(1.3); th=[threading.Thread(target=run,args=(n,out)) for n in L]; [x.start() for x in th]; [x.join() for x in th]; w.wait()
    for n in L:
        F,ft=out[n]
        for k_,(P,B,Q) in F.items():
            P=np.array(P); v=np.diff(P,axis=0); j=np.linalg.norm(np.diff(v,axis=0),axis=1)*1000; s='copy %d %-11s way %.1f mm/frame, body jerk %.1f / %.1f'%(n,k_,1000*np.linalg.norm(v,axis=1).mean(),np.median(j),np.percentile(j,99))
            if Q: Q=np.array(Q); u=np.linalg.norm(np.diff(Q,n=2,axis=0),axis=2)*1000; m=np.linalg.norm(np.diff(Q,axis=0),axis=2)*1000; f=u.mean(1); s+=' | robe moves %.1f, jerk %.1f, frames with over 2 usual %d of %d, worst point %.0f'%(m.mean(),np.median(f),(f>2*np.median(f)).sum(),len(f),u.max())
            print(s)
