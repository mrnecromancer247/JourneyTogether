"""liftwait.py <copies> [seconds]: wait until these copies are through the Summit's opening and hang at the place where the flight begins."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
c=[C(int(n)) for n in sys.argv[1].split(',')]; T=time.time(); L=float(sys.argv[2]) if len(sys.argv)>2 else 95
while time.time()-T<L and not all(x.f(x.barn+0xc8)[0]<5 and x.f(x.barn+0xc4)[0]>150 for x in c): time.sleep(.4)
print('after %.0f s'%(time.time()-T),[[round(v) for v in x.f(x.barn+0xc0,3)] for x in c])
