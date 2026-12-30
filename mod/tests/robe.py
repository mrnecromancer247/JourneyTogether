"""robe.py <copy>: raw per-point arrays of one robe piece (element 2 = own, 4 = others)."""
import ctypes,struct,sys,time
import numpy as np
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
c=sys.argv[1]; h=k.OpenProcess(0x10,False,int(open('D:/DEV/JourneyTogether/runtime/pid'+c).read()))
def rd(a,n): b=ctypes.create_string_buffer(n); return b.raw if k.ReadProcessMemory(h,a,b,n,None) else None
import re
g=[int(x,16) for x in re.findall(r'game object ([0-9A-F]+)',open('D:/DEV/JourneyTogether/runtime/journey%s.log'%c,errors='replace').read())][-1]
cb=struct.unpack('<Q',rd(g+0x108,8))[0]
seen=0
for i in range(0x300):
    st=struct.unpack('<i',rd(cb+0x270080+i*0xe0+0x98,4))[0]
    if st not in(1,2): continue
    e=struct.unpack('<i',rd(cb+0x80+i*0xd00+0xc94,4))[0]
    if e not in (2,4): continue
    seen+=1
    if seen>2: break
    print('piece',i,'element',e,'state',st)
    rec=rd(cb+0x270080+i*0xe0,0xe0); print(' rec',[int(x) if -100000<x<100000 else hex(x&0xffffffff) for x in np.frombuffer(rec,'<i4').tolist()])
    for name,base,size in (('2a0080',0x2a0080,0x200),('300080',0x300080,0x200),('360080',0x360080,0x80),('378080',0x378080,0x100),('3a8080',0x3a8080,0x180),('540080',0x540080,0x180),('588080',0x588080,0x200)):
        r=rd(cb+base+i*size,size); print(' ',name,'f32',np.round(np.frombuffer(r,'<f4')[:12],3).tolist()); print('      f16',np.round(np.frombuffer(r,'<f2')[:16].astype(float),3).tolist(),'u8',list(r[:16]))
