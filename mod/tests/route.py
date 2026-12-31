"""route.py <copies> [seconds] [lead]: the Canyon from the first slide through the sunny one on foot, steered by walk.py; copy 1 starts <lead> s earlier. For every zone of music: when the traveller came into it and when the voice of its piece began to live, the difference, and the pieces that live."""
import sys,time,struct,re,subprocess,threading; a=sys.argv[:]; sys.argv=['x',a[1]]; sys.path.insert(0,'.')
src=open('music.py',encoding='utf8').read(); exec(src[:src.index('def run')]); D=float(a[2]) if len(a)>2 else 60; LEAD=float(a[3]) if len(a)>3 else 0
Z={'M_4m4':(392,862,142,416,902,181),'M_4m6b':(386.7,808.5,221.3,471.6,901.9,248.6),'M_4m6b_end':(9.9,708.1,458.6,125.7,770.5,607.6),'M_4m8L1':(123.3,505,647,563,734,930)}
E={n:emitters(n) for n in C_}; T=time.time(); log={n:[] for n in C_}
def drive(n):
    if n>1: time.sleep(LEAD)
    subprocess.run([sys.executable,'put.py',str(n),str(404+n*.7),'884','165','1.5'],stdout=subprocess.DEVNULL)
    for x,z,near in((425,185,6),(430,235,8),(400,268,10),(68,533,8)): subprocess.run([sys.executable,'walk.py',str(n),str(x),str(z),str(near),'60'],stdout=subprocess.DEVNULL,timeout=70)
ts=[threading.Thread(target=drive,args=(n,),daemon=True) for n in C_]; [t.start() for t in ts]; nxt=0
while time.time()-T<D:
    for n in C_: log[n].append((time.time()-T,C_[n].f(C_[n].barn+0xb0+0x2260,3),set(alive(n))))
    time.sleep(.04)
for n in C_:
    print('copy',n); 
    for name,(x,y,z,X,Y,V) in Z.items():
        i=next((t for t,p,s in log[n] if x<=p[0]<=X and y<=p[1]<=Y and z<=p[2]<=V),None); b=next((t for t,p,s in log[n] if name in s),None); print('  %-10s in the zone %s, lives %s%s'%(name[2:],'%.2f'%i if i else '-','%.2f'%b if b else '-',', after %.2f s'%(b-i) if i and b else ''))
    last=None
    for t,p,s in log[n]:
        if s!=last: print('   %5.1f s at %4.0f %4.0f %4.0f:'%(t,*p),' '.join(x[2:] for x in sorted(s))); last=s
    print('   end at %.0f %.0f %.0f'%log[n][-1][1])
sys.stdout.flush(); import os; os._exit(0)
