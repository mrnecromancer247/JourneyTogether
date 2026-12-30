"""finished.py <copies, as 1,3> <times>: test copies only: how many times this traveller has finished the game (stats, game+0x170, +0x54); from 1 on the first level opens its doors to the levels. Before loading the level."""
import sys; sys.path.insert(0,'.')
from procmem import *
k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
for n in map(int,sys.argv[1].split(',')):
    c=C(n); a=c.q(c.g+0x170)+0x54; h=k.OpenProcess(0x38,False,int(open(R+'pid%d'%n).read())); was=struct.unpack('<i',c.rd(a,4))[0]
    k.WriteProcessMemory(h,a,struct.pack('<i',int(sys.argv[2])),4,None); print('copy',n,'finished',was,'->',struct.unpack('<i',c.rd(a,4))[0])
