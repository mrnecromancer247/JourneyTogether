"""awardtest.py time <copy> | queue <copy> [number]: tests of the ending's achievements in a running test copy. time: count the present companion as the one of nearly the whole journey; queue: show the achievements kept until the next journey, or add one."""
import sys,struct,ctypes; sys.path.insert(0,'.')
from procmem import *
c=C(int(sys.argv[2])); W=ctypes.WinDLL('kernel32'); W.OpenProcess.restype=ctypes.c_void_p; W.WriteProcessMemory.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p]
h=W.OpenProcess(0x38,False,int(open(R+'pid'+sys.argv[2]).read())); wr=lambda a,b:W.WriteProcessMemory(h,a,b,len(b),None); u=lambda a:struct.unpack('<I',c.rd(a,4))[0]
if sys.argv[1]=='time':
    m=c.q(c.g+0x180); n=u(m+0x12560); peer=c.rd(m+0x11d64,0x34).split(b'\0')[0]
    for i in range(min(n,20)):
        name=c.rd(m+0x11fa0+i*0x3c,0x34).split(b'\0')[0]; print(i,name,c.f(m+0x11fd4+i*0x3c)[0],'<- now' if name==peer else '')
        if name==peer: wr(m+0x11fd4+i*0x3c,struct.pack('<f',1e7))
    print('peers',n,'flags',c.rd(m+0x11db4,2).hex())
else:
    q,k=c.b+0x3cb7950,c.b+0x3cb79d0; n=u(k)
    if len(sys.argv)>3: wr(q+4*n,struct.pack('<I',int(sys.argv[3]))); n+=1; wr(k,struct.pack('<I',n))
    print('kept',list(struct.unpack('<%dI'%n,c.rd(q,4*n))) if n else [])
