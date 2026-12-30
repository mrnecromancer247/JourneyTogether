"""holds.py <level> [copies]: running level elements that set the traveller's controls (SetDudeIMParams, GrindToPos, HijackLocal...)."""
import sys; sys.path.insert(0,'.')
from procmem import *; from els import *
import threading
R0={}
def one(n):
    c=C(n); r=[]
    for ty in ('SetDudeIMParams','GrindToPos','HijackLocalPlayer','DisablePlayerInput'):
        I=ids(sys.argv[1],ty)
        for i,a in (ptrs(n,I) if I else {}).items():
            if c.rd(a+9,1)[0]: r.append((I[i][0],re.findall(r'(setDirControl|vDirControl|setSpeedMult|vSpeedMult|lifetime) = ([\w.+-]+)',I[i][1]) if ty[0]=='S' else ''))
    d=c.barn+0xb0; R0[n]=(r,struct.unpack('<8f',c.rd(c.barn+0x1b0+0x1c50,32)))
T=[threading.Thread(target=one,args=(int(n),)) for n in (sys.argv[2] if len(sys.argv)>2 else '1,2,3,4').split(',')]
[t.start() for t in T]; [t.join() for t in T]
for n in sorted(R0): print('copy',n); [print('   ',*x) for x in R0[n][0]]
