"""hidecloth.py <copy> <name,name|none>: test aid, draw or skip the cloth of given characters (me, game, slot0..2)."""
import sys; A=sys.argv[1:]; sys.argv=[sys.argv[0],'0.05']
exec(open('tint.py').read().split("'0.05']\n",1)[1].split('for c,(b,v) in zip(cs,views):\n    at=')[0])
w=ctypes.WinDLL('kernel32'); w.OpenProcess.restype=ctypes.c_void_p; w.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
for c,(b,v) in zip(cs,views):
    if c.n!=int(A[0]): continue
    h=w.OpenProcess(0x38,False,dict(pids)[c.n]); at=Q(c,c.game+0x108)
    for nm,d in [('me',b+0xb0),('game',b+0x146f0)]+[('slot%d'%i,x) for i,x in enumerate(c.d)]:
        for q in pieces(c,d):
            i=(q-at-0x80)//0xd00; st=2 if nm in A[1].split(',') else 1
            w.WriteProcessMemory(h,at+0x270118+i*0xe0,struct.pack('<I',st),4,None)
            r=rd(c,at+0x270080+i*0xe0,0xe0); print('#',c.n,nm,i,'state',struct.unpack_from('<I',r,0x98)[0],'dist %.2f %.2f'%F(r,0xd0,2))
