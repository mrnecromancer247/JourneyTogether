"""cages.py: Canyon, fresh level: each of the four flag cages is touched by another traveller; are the cage, its branch and the counter done in all four copies?"""
import sys,subprocess,time; sys.path.insert(0,'.')
from fires import *
N=names('Canyon'); W=[i for i,k in N.items() if k[1] in('EventOnClothColor49_G','EventOnClothColor50_G','EventOnClothColor51_G','EventOnClothColor53_G','Branch12_G1','Branch13_G1','Branch14_G1','Branch15_G1','EventOnCounterReached1_G1') or k[2]=='IncrementCounterTrigger']
run=lambda *a:subprocess.Popen([sys.executable,*map(str,a)],stdout=subprocess.DEVNULL)
TOT={i:[0]*4 for i in W}; fires()
for who,p in ((4,(449.4,841.5,208.9)),(3,(466.2,845.3,174.3)),(2,(435.4,845.1,173.9)),(1,(463.4,844.1,209.1))):
    run('put.py',who,p[0]+.5,p[1]+.3,p[2]+.5,3); time.sleep(.5); run('pad.py',who,'B','1.2').wait(); time.sleep(7); o=fires(); c=C(who)
    print('== copy',who,'at',p,'ended at',[round(v,1) for v in c.f(c.barn+0xc0,3)])
    for i in sorted(W):
        s=[o[n].get(i,(0,0,0,0)) for n in (1,2,3,4)]; TOT[i]=[a+x[0] for a,x in zip(TOT[i],s)]; on=' '.join('%d%d'%x[2:] for x in s)
        print('  %s%4d %-28s starts so far %s on %s'%('!' if len({min(t,1) for t in TOT[i]})>1 else ' ',i,N[i][1],TOT[i],on))
    sys.stdout.flush()
