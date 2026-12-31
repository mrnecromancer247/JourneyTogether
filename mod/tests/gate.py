"""gate.py [passes]: does the thin zone that starts the rhythmic music of the Canyon (3 m, EventFromRegion213_G) notice a traveller who flies through it? Copy 1 is moved straight through at several speeds from 55 m away; the zone is made ready again (+0xa) before every pass."""
import sys,time,struct,ctypes; sys.path.insert(0,'.')
from procmem import *; from els import *
k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
c=C(1); h=k.OpenProcess(0x438,False,int(open(R+'pid1').read())); I={i:v for i,v in ids('Canyon','EventFromRegion').items() if v[0]=='EventFromRegion213_G'}; e=next(iter(ptrs(1,I).values())); d=c.barn+0xb0
def w(a,b): k.WriteProcessMemory(h,a,b,len(b),None)
def at(p):
    b=struct.pack('<4f',*p,1)
    for a in(0x10,0x90,0x1bf0): w(d+a,b)
    for a in(0x20,0x1c00): w(d+a,bytes(16))
import math; A=(430,870,182.); B=(427,870,252.); L=math.dist(A,B)
for v in map(int,sys.argv[2:] or (8,12,16,20,25,30)):
    hit=0; N=int(sys.argv[1]) if len(sys.argv)>1 else 5
    for n in range(N):
        t=time.time()
        w(e+0x62,b'\0'); w(e+0xa,b'\1'); w(e+0x64,bytes(4)) # the zone chooses its next look itself; the passes begin at different moments of that wait
        while time.time()-t<.12+3.1*n/N: at(A); time.sleep(.003)
        t=time.time()
        while (s:=(time.time()-t)*v)<L: at([a+(b-a)*s/L for a,b in zip(A,B)]); time.sleep(.003)
        hit+=c.rd(e+0xa,1)[0]==0
    print('%2d m/s: noticed %d of %d'%(v,hit,N),flush=True)
