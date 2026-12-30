"""jitter.py [seconds] [walk] [copies]: does the cloth of a robe tremble? Every point of every robe, every frame, against the traveller's own place.
still = share of frames in which the cloth was not computed at all; shake = how much a point's movement changes from frame to frame, against the movement itself (smooth cloth: small)."""
import sys,time,struct,threading,subprocess
import numpy as np
from procmem import *
from jerk import piece
import os
T=float(sys.argv[1]) if len(sys.argv)>1 else 5; WALK='walk' in sys.argv; L=[int(a) for a in sys.argv[2:] if a.isdigit()] or [n for n in (1,2,3,4) if os.path.exists(R+'pid%d'%n)]
def run(n,out):
    c=C(n); cl=c.q(c.g+0x108); who={'me':(c.barn+0xb0,2)}; t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); m=re.findall(r'players created: (\w+) (\w+) (\w+)',t)
    if c.rd(c.barn+0xa2,1)!=b'\0': who['game friend']=(c.barn+0x146f0,4)
    for i,d in enumerate([int(x,16) for x in m[-1]] if m else []):
        if (re.findall(r'slot %d (released|appears|disappears)'%i,t) or [''])[-1]=='appears': who['friend%d'%i]=(d,4)
    rob={k_:piece(c,cl,d,e) for k_,(d,e) in who.items()}; F={k_:[] for k_ in who}; ft=[]; last=None; end=time.time()+T
    while time.time()<end:
        f=c.rd(c.b+0x3c94294,4)
        if f==last: time.sleep(.0004); continue
        last=f; ft.append((time.perf_counter(),struct.unpack('<I',f)[0])); time.sleep(.005)
        for k_,(d,e) in who.items():
            if rob[k_]:
                a,m=rob[k_]; q=np.frombuffer(c.rd(cl+0x2a0080+a*16,16*m),'<f4').reshape(-1,4)[:,:3].copy(); F[k_].append(q-np.frombuffer(c.rd(d+0x10,12),'<f4'))
    out[n]=(F,ft)
if __name__=='__main__':
    out={}; w=None
    if WALK: w=subprocess.Popen([sys.executable,'pad.py',','.join(map(str,L)),'NONE',str(T+1.5),'.5','1']); time.sleep(1.2)
    th=[threading.Thread(target=run,args=(n,out)) for n in L]; [x.start() for x in th]; [x.join() for x in th]; w and w.wait()
    for n in L:
        F,ft=out[n]; dt=np.diff([x[0] for x in ft])*1000; sk=np.diff([x[1] for x in ft]); print('copy %d: frame median %.1f ms, p99 %.1f, longest %.1f; frames missed by the meter %d'%(n,np.median(dt),np.percentile(dt,99),dt.max(),(sk-1).sum()))
        for k_,A in F.items():
            if len(A)<20: print('   ',k_,'no robe'); continue
            A=np.array(A); v=np.diff(A,axis=0); s=np.linalg.norm(v,axis=2); j=np.linalg.norm(np.diff(v,axis=0),axis=2); D=s.mean(1); J=j.mean(1)
            print('    %-12s points %d moves %.2f mm/frame, still %.0f%%, shake %.2f, jolts (over 5 usual) %d, biggest %.0f mm'%(k_,A.shape[1],1000*D.mean(),100*(s.max(1)<1e-6).mean(),j.mean()/max(s.mean(),1e-9),(J>5*np.median(J)).sum(),1000*j.max()))
