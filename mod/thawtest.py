"""thawtest.py: Mountain, fresh level: copy 1 goes alone to a far frozen cloth and sings; then copy 3 goes there silently. Prints for the strips near that place: heat, simulated, told (+0xccc)."""
import sys,subprocess,time; sys.path.insert(0,'.')
from frozen import *
run=lambda *a:subprocess.Popen([sys.executable,*map(str,a)],stdout=subprocess.DEVNULL); AT=(243.5,50,223)
def show(n,w):
    c=C(n); r=[]
    for i,l in strips(c):
        for x in l:
            p=c.f(x+0x40,3)
            if abs(p[0]-AT[0])<15 and abs(p[2]-AT[2])<15 and c.rd(x+0xc68,1)[0]: h=heat(c,x); r.append('%d: heat %.2f sim %d told %d'%(i,h[0],h[1],c.rd(x+0xccc,1)[0]))
    print(w,'copy',n,r,flush=True)
a=run('put.py',1,*AT,17); time.sleep(6); show(1,'before the song'); show(3,'before the song'); run('pad.py',1,'B',1.5).wait(); time.sleep(2.5); show(1,'after the song'); show(3,'after the song'); a.wait()
a=run('put.py',1,215,51,367,14); time.sleep(1); b_=run('put.py',3,*AT,12)
for t in range(3): time.sleep(3.3); show(3,'copy 3 there, silent')
b_.wait()
