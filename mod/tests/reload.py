"""reload.py <level>: load a level afresh in all four copies, wait until it is there, count events again."""
import sys,time; sys.path.insert(0,'.')
from fires import *
L=sys.argv[1]; log=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read().count(' epoch '); was=[log(n) for n in (1,2,3,4)]
for n in (1,2,3,4): tell(n,"game:QueueLevel([[Level_%s]],true,true)"%L)
t=time.time()
while time.time()-t<30 and any(log(n)==w for n,w in zip((1,2,3,4),was)): time.sleep(.2)
time.sleep(6 if len(sys.argv)<3 else float(sys.argv[2]))
for n in (1,2,3,4): tell(n,'@trace')
time.sleep(.3); names(L); fires(); print('loaded in %.0f s'%(time.time()-t))
