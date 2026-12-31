"""hall.py <copies> [seconds] [x,z of copy 1] [x,z of copy 2]...: everybody goes on foot, jumping, from the slide into the sunny hall of the Canyon, each on a line of their own, through the wall that starts the rhythmic music (EventFromRegion213_G).
Says when each crossed the wall, how fast, and when the piece M_4m6b began to live."""
import sys,time,struct,re,subprocess,math; a=sys.argv[:]; sys.argv=['x',a[1]]; sys.path.insert(0,'.')
src=open('music.py',encoding='utf8').read(); exec(src[:src.index('def run')]); D=float(a[2]) if len(a)>2 else 40; LINE={1:'425,300',2:'412,300',3:'440,300',4:'400,300'}; LINE.update({i+1:v for i,v in enumerate(a[3:])}); path={n:[] for n in C_}
E={n:emitters(n) for n in C_}; go=[subprocess.Popen([sys.executable,'put.py',str(n),str(424+n*.7-1.5),'847','203','1.5'],stdout=subprocess.DEVNULL) for n in C_]; [p.wait() for p in go]
W=[subprocess.Popen([sys.executable,'walk.py',str(n),*LINE[n].split(',')[:2],'6',str(D-2),'jump'],stdout=subprocess.DEVNULL) for n in C_]
mid=lambda x:224.2+(x-387.5)*.294; T=time.time(); hist={n:[] for n in C_}; cross={}; born={}
while time.time()-T<D:
    t=time.time()-T
    for n in C_:
        p=C_[n].f(C_[n].barn+0xc0,3); hist[n]=[h for h in hist[n] if t-h[0]<.3]+[(t,p)]; s=p[2]-mid(p[0])
        if not path[n] or t-path[n][-1][0]>3: path[n].append((t,p))
        if n not in cross and s>0: o=hist[n][0]; cross[n]=(t,p,math.dist(p,o[1])/max(t-o[0],.01))
        if n not in born and 'M_4m6b' in alive(n): born[n]=t
    time.sleep(.03)
[w.terminate() for w in W]
for n in C_:
    c=cross.get(n); print('   way:',' > '.join('%.0f %.0f %.0f'%tuple(p) for t,p in path[n])); print('copy',n,'crossed at %.1f s, %.0f %.0f %.0f, %.1f m/s'%(c[0],*c[1],c[2]) if c else 'did not cross, at %.0f %.0f %.0f'%hist[n][-1][1],'| rhythmic music',('at %.1f s, %+.2f s after'%(born[n],born[n]-c[0]) if c else 'at %.1f s'%born[n]) if n in born else 'NEVER')
sys.stdout.flush(); import os; os._exit(0)
