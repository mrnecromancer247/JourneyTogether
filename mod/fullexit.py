"""fullexit.py <level> <zone> <next level> <who walks> <goal x> <goal z> <altar x> <y> <z> <altar branch>: all four are put at the altar, the seating is started, the vision runs, everybody stands up, then one traveller WALKS into the light from there."""
import sys,subprocess as S,time,re,os; sys.path.insert(0,'.')
from fires import *
L,zone,nx,who,gx,gz,ax,ay,az,br=sys.argv[1:11]; ax,ay,az=map(float,(ax,ay,az)); py=lambda *a:S.Popen([sys.executable,*map(str,a)],stdout=S.DEVNULL)
log=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); T=time.time(); say=lambda *a:print('%3.0f s'%(time.time()-T),*a,flush=True)
S.Popen(['sh','awake.sh','200'],stdout=S.DEVNULL,stderr=S.DEVNULL); S.run([sys.executable,'reload.py',L,'5']); m={n:len(log(n)) for n in (1,2,3,4)}; new=lambda n:log(n)[m[n]:]
[p.wait() for p in [py('put.py',n,ax+(n-2.5)*.8,ay,az,2) for n in (1,2,3,4)]]; c=[C(n) for n in (1,2,3,4)]; where=lambda:[[round(v,1) for v in x.f(x.barn+0xc0,3)] for x in c]; say('at the altar',where())
S.run([sys.executable,'fire.py','1,2,3,4',L,br],stdout=S.DEVNULL)
def until(f,t):
    e=time.time()+t
    while time.time()<e:
        if f(): return True
        time.sleep(.3)
    return False
say('all seated',until(lambda:all('seated at' in new(n) for n in (1,2,3,4)),25)); say('vision began for all',until(lambda:all('vision begins' in new(n) for n in (1,2,3,4)),25))
def moved():
    a=where(); py('pad.py','1,2,3,4','NONE',.4,0,1).wait(); time.sleep(.3); b=where(); return min(sum((x-y)**2 for x,y in zip(p,q))**.5 for p,q in zip(a,b))
def canwalk():
    ok=[]
    for _ in range(3):
        ok.append(moved()); time.sleep(.3)
        if not .15<ok[-1]<4: time.sleep(1); return False  # a jump at the vision's start is not walking
    return True
say('everybody can walk again',until(canwalk,110),where())
for n in (1,2,3,4): print('  copy',n,[l[13:75] for l in new(n).split('\n') if re.search('seated|vision|standing up|up after|crash',l)][:6])
if zone=='none': sys.exit()
sys.stdout.flush(); S.run([sys.executable,'walkexit.py',L,zone,nx,who,'0','0','0',gx,gz,'asis'])
