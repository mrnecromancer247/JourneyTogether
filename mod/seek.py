"""seek.py <copy> <x> <z> [radius] [seconds]: walk to a place by short pushes, learning after each push which way the stick leads (the camera turns). Tells where it ended."""
import sys,time,subprocess,math; sys.path.insert(0,'.')
from procmem import *
n=int(sys.argv[1]); X,Z=float(sys.argv[2]),float(sys.argv[3]); R0=float(sys.argv[4]) if len(sys.argv)>4 else .5; T=time.time()+(float(sys.argv[5]) if len(sys.argv)>5 else 15)
c=C(n); P=lambda:(lambda p:(p[0],p[2]))(c.f(c.barn+0xc0,3)); ang=None; stick=0.
seated=lambda:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read().count('seated at the altar'); s0=seated()
while time.time()<T and seated()==s0:
    p=P(); d=math.dist(p,(X,Z))
    if d<R0: break
    want=math.atan2(Z-p[1],X-p[0]); stick=0. if ang is None else want-ang
    subprocess.run([sys.executable,'pad.py',str(n),'NONE','%.2f'%min(.7,max(.22,d/5)),'%.3f'%math.sin(stick),'%.3f'%math.cos(stick)],stdout=subprocess.DEVNULL); time.sleep(.3)
    q=P(); mv=math.dist(p,q)
    if mv>.12: a=math.atan2(q[1]-p[1],q[0]-p[0]); new=a-stick; ang=new
p=P(); print('copy %d at %.1f %.1f, %.2f m off%s'%(n,*p,math.dist(p,(X,Z)),', seated' if seated()>s0 else ''))
