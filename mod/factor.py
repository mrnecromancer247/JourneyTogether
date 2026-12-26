"""factor.py <copy> [value]: show (or set) the distance up to which robes are drawn subdivided, and how full the draw buffers are."""
import sys; A=sys.argv[1:]; sys.argv=[sys.argv[0],'0.05']
exec(open('tint.py').read().split("'0.05']\n",1)[1].split('for c,(b,v) in zip(cs,views):\n    at=')[0])
w=ctypes.WinDLL('kernel32'); w.OpenProcess.restype=ctypes.c_void_p; w.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
for c,(b,v) in zip(cs,views):
    if c.n!=int(A[0]): continue
    p=Q(c,Q(c,0x140000000+0x3ce2220)+8); at=Q(c,c.game+0x108); old=F(rd(c,p,4),0,1)[0]
    if len(A)>1: w.WriteProcessMemory(w.OpenProcess(0x38,False,dict(pids)[c.n]),p,struct.pack('<f',float(A[1])),4,None)
    print('# copy',c.n,'factor',old,'->',F(rd(c,p,4),0,1)[0],'indices',[I(c,at+0x667390+k*0x630) for k in range(7)])
    for nm,d in [('me',b+0xb0),('game',b+0x146f0)]+[('slot%d'%i,x) for i,x in enumerate(c.d)]:
        for q in pieces(c,d)[:1]:
            i=(q-at-0x80)//0xd00; r=rd(c,at+0x2700d4+i*0xe0,0x88); print('#   ',nm,'piece',i,'size %.3g * %.3g'%(F(r,0x80,1)[0],F(r,0x7c,1)[0]))
