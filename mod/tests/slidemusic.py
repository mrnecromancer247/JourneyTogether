"""slidemusic.py <copies> [seconds] [x y z] [to x z]: everybody slides down the Canyon for real (stick held forward from one start, or steered to a place by walk.py); every half second: place, number of sounds, living pieces of music. At the end the commonest sounds at the fullest moment."""
import sys,time,struct,re,subprocess,threading,mmap,collections; a=sys.argv[:]; sys.argv=['x',a[1]]; sys.path.insert(0,'.')
src=open('music.py',encoding='utf8').read(); exec(src[:src.index('def run')]); D=float(a[2]) if len(a)>2 else 40; P0=list(map(float,a[3:6])) if len(a)>5 else [404,884,165]
E={n:emitters(n) for n in C_}; m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad')
def stick(y):
    for n in C_: m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',0,0,0,0,int(y*32767),0,0)
ps=[subprocess.Popen([sys.executable,'put.py',str(n),str(P0[0]+n*.7),str(P0[1]),str(P0[2]),'3.5'],stdout=subprocess.DEVNULL) for n in C_]; [p.wait() for p in ps]
if len(a)>7: W_=[subprocess.Popen([sys.executable,'walk.py',str(n),a[6],a[7],'6',str(D)],stdout=subprocess.DEVNULL) for n in C_]
else: stick(1)
T=time.time(); rows={n:[] for n in C_}; full={n:(0,'') for n in C_}
def look(n):
    f=R+'journey%d.log'%n
    while time.time()-T<D:
        p=len(open(f,'rb').read()); subprocess.run(['sh','lua.sh',str(n),'@sounds'],capture_output=True); t=''
        for _ in range(40):
            t=open(f,'rb').read()[p:].decode('latin1')
            if '[sounds] end' in t: break
            time.sleep(.03)
        e=re.search(r'end: (\d+)',t); e=int(e[1]) if e else -1; pos=C_[n].f(C_[n].barn+0xc0,3); rows[n].append((time.time()-T,e,pos,sorted(alive(n))))
        if e>full[n][0]: full[n]=(e,t)
        time.sleep(.4)
L=[threading.Thread(target=look,args=(n,)) for n in C_]; [t.start() for t in L]; [t.join() for t in L]; stick(0)
for n in C_:
    print('copy',n); last=None
    for t,e,p,al in rows[n]:
        if al!=last or e>900 or int(t)%5==0 and t-int(t)<.6: print('  %4.1f s at %4.0f %4.0f %4.0f sounds %4d'%(t,*p,e),' '.join(x[2:] for x in al)); last=al
    c=collections.Counter(re.findall(r'len (\d+) loop (\d)',full[n][1])); print('  fullest: %d;'%full[n][0],' '.join('%s%s x%d'%(k_[0],'L' if k_[1]=='1' else '',v) for k_,v in c.most_common(12)))
