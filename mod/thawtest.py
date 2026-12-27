"""thawtest.py: Mountain, a minute after the level began (nobody can sing or walk during its opening flight). Copy 3 goes round close to a frozen cloth and sings while the others are 180 m away; then copy 2 comes and stands.
Prints heat (part of the strip that is warm) / simulated / told (+0xccc) of the strip at that place."""
import sys,subprocess,time; sys.path.insert(0,'.')
from frozen import *
run=lambda *a:subprocess.Popen([sys.executable,*map(str,a)],stdout=subprocess.DEVNULL); FAR=(243.5,50,223)
def show(n,w):
    c=C(n); r=[]
    for i,l in strips(c):
        for x in l:
            p=c.f(x+0x40,3)
            if abs(p[0]-225)<4 and abs(p[2]-405.5)<4 and p[1]<60: h=heat(c,x); r.append('%.2f/%d/%d'%(h[0],h[1],c.rd(x+0xccc,1)[0]))
    print(w,'copy',n,r,flush=True)
far=[run('put.py',n,FAR[0]+n,FAR[1],FAR[2],27) for n in(1,2,4)]; time.sleep(3)
for n in(3,2): show(n,'before')
for k_,(x,z) in enumerate(((225.4,405.5),(225.1,405.0),(225.7,406),(225.4,404.6),(226.2,405.4),(224.6,405.7),(225.4,405.2),(225.8,404.9))):
    run('put.py',3,x,54.2,z,.6).wait(); (run('pad.py',3,'B',.8).wait() if k_%2 else time.sleep(.8)); show(3,'close %d'%k_)
time.sleep(1); show(2,'far away'); [x.wait() for x in far]
a=run('put.py',3,*FAR,8); b_=run('put.py',2,223.4,54,407,7); time.sleep(2); show(2,'came 2 s ago'); time.sleep(3.5); show(2,'came 5 s ago'); b_.wait()
