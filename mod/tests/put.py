"""put.py <copy> <x> <y> <z> [seconds]: hold a test copy's traveller exactly there (feet), whatever the camera does; tp.sh misses by metres."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
n=int(sys.argv[1]); c=C(n); h=k.OpenProcess(0x438,False,int(open(R+'pid%d'%n).read())); d=c.barn+0xb0; p=struct.pack('<4f',*map(float,sys.argv[2:5]),1); t=time.time()+(float(sys.argv[5]) if len(sys.argv)>5 else .5)
while time.time()<t:
    for a in (0x10,0x90,0x1bf0): k.WriteProcessMemory(h,d+a,p,16,None)
    for a in (0x20,0x1c00): k.WriteProcessMemory(h,d+a,bytes(16),16,None)
    time.sleep(.004)
print('copy',n,'feet',[round(v,1) for v in c.f(d+0x10,3)],'chest',[round(v,1) for v in c.f(d+0x2260,3)])
