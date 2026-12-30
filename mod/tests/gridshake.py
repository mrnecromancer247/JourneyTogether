"""gridshake.py <copy> <seconds>: test only: moves the points of one small awake piece of cloth to and fro from outside while the game works with them, as the race in the game does.
Without PatchGrid (start with JT_NOGRID=1) the copy must crash at 1e03d9, with it it must live."""
import sys,time,struct; sys.path.insert(0,'.')
from procmem import *
k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
n=int(sys.argv[1]); c=C(n); cl=c.q(c.g+0x108); h=k.OpenProcess(0x438,False,int(open(R+'pid%d'%n).read())); T=time.time(); w=0; t=0; P=[]
while time.time()-T<float(sys.argv[2]):
    if time.time()-t>.25:
        t=time.time(); d=c.rd(cl+0x270080,0x300*0xe0); P=[]
        for i in range(0x300):
            a,_,_,_,num=struct.unpack_from('<5I',d,i*0xe0+0x44)
            if 3<num<60 and struct.unpack_from('<I',d,i*0xe0+0x98)[0]==1: P.append((num,a,i))
        P.sort(); P=P[:3]
        if not any(d[:64]) and not P: print('copy is gone after %.1f s'%(time.time()-T)); break
    for num,a,i in P:
        at=cl+0x2a0080+16*a; q=c.rd(at,16*num); v=list(struct.unpack('<%df'%(4*num),q)); s=(.3,-.3)[w&1]
        for j in range(num//2): v[4*j+2]+=s
        k.WriteProcessMemory(h,at,struct.pack('<%df'%(4*num),*v),16*num,None); w+=1
t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); print('pieces',[p[2] for p in P],'moved',w,'times; crash:',re.findall(r'\[crash\] at.*',t)[-1:] or 'none')
