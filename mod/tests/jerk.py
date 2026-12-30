"""jerk.py [seconds] [lx ly]: do travellers and their robes move evenly? All copies walk; every frame of every copy is read. For my own traveller and the friend's:
speed steps of the body (how much the way per frame changes from frame to frame, in % of the way; "stops" = frames in which a walking body stood still) and the same for the robe's hem."""
import os,sys,time,struct,threading,subprocess,statistics as S
from procmem import *
T=float(sys.argv[1]) if len(sys.argv)>1 else 6; ST=sys.argv[2:4] or ['.5','1']
def piece(c,cl,d,want):
    g=c.q(d+0x9b40); best=None
    if not g: return None
    for j in range(min(8,struct.unpack('<i',c.rd(g+0x91b0,4))[0])):
        p=c.q(g+j*32); p=c.q(p+0x10) if p else 0; p=c.q(p+0x18) if p else 0
        if not p or struct.unpack('<i',c.rd(p+0xc94,4))[0]!=want: continue
        i=(p-cl-0x80)//0xd00; r=c.rd(cl+0x270080+i*0xe0,0x60); at,=struct.unpack_from('<I',r,0x44); n,=struct.unpack_from('<I',r,0x54)
        if n and (not best or n>best[1]): best=(at,n)
    return best
def run(n,out):
    c=C(n); cl=c.q(c.g+0x108); who={'me':(c.barn+0xb0,2)}
    t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); sh=[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]
    if c.rd(c.barn+0xa2,1)!=b'\0': who['friend(game)']=(c.barn+0x146f0,4)
    for i,d in enumerate(sh):
        if (re.findall(r'slot %d (released|appears|disappears)'%i,t) or [''])[-1]=='appears': who['friend(mod)']=(d,4)
    rob={k_:piece(c,cl,d,e) for k_,(d,e) in who.items()}; F={k_:[] for k_ in who}; last=None; end=time.time()+T
    while time.time()<end:
        f=c.rd(c.b+0x3c94294,4)
        if f==last: time.sleep(.0005); continue
        last=f; now=time.perf_counter(); time.sleep(.004)
        for k_,(d,e) in who.items():
            p=struct.unpack('<3f',c.rd(d+0x10,12)); h=None
            if rob[k_]:
                a,m=rob[k_]; q=struct.unpack('<%df'%(4*m),c.rd(cl+0x2a0080+a*16,16*m)); ys=sorted(range(m),key=lambda i:q[i*4+1])[:max(3,m//5)] if not F[k_] else F[k_][0][3]; h=tuple(sum(q[i*4+x] for i in ys)/len(ys)-p[x] for x in range(3))
            else: ys=None
            F[k_].append((now,p,h,ys))
    out[n]=F
def steps(P):
    v=[tuple(b-a for a,b in zip(x,y)) for x,y in zip(P,P[1:])]; L=[sum(a*a for a in x)**.5 for x in v]; J=[sum((b-a)**2 for a,b in zip(x,y))**.5 for x,y in zip(v,v[1:])]; return L,J
if __name__=='__main__':
    run_=[n for n in (1,2,3,4) if os.path.exists(R+'pid%d'%n)] if 'os' in globals() else [1,2]
    out={}; w=subprocess.Popen([sys.executable,'pad.py',','.join(map(str,run_)),'NONE',str(T+1.5),*ST]); time.sleep(1.2); th=[threading.Thread(target=run,args=(n,out)) for n in run_]; [x.start() for x in th]; [x.join() for x in th]; w.wait()
    for n,F in sorted(out.items()):
        for k_,L_ in F.items():
            dt=[b[0]-a[0] for a,b in zip(L_,L_[1:])]; L,J=steps([x[1] for x in L_]); m=S.mean(L) or 1e-9; hem=[x[2] for x in L_ if x[2]]
            a='copy %d %-13s frames %d (%.1f ms) way %.3f per frame, body step change median %.0f%% p95 %.0f%%, stops %d'%(n,k_,len(L_),1000*S.median(dt),m,100*S.median(J)/m,100*sorted(J)[int(.95*len(J))]/m,sum(x<.15*m for x in L))
            if len(hem)>9: l,j=steps(hem); a+=' | hem moves %.3f, change median %.3f p95 %.3f'%(S.mean(l),S.median(j),sorted(j)[int(.95*len(j))])
            print(a)
