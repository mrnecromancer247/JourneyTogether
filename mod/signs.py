"""signs.py [seconds]: the sign above a singing traveller (figure at traveller+0x2240) in every running copy: strength now and where it is; must return to 0 after a song."""
import ctypes,re,struct,sys,time
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'
def rd(h,a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
for n in '1234':
    h=k.OpenProcess(0x10,False,int(open(R+'pid'+n).read())); g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%s.log'%n,encoding='utf8',errors='replace').read())[-1],16)
    q=lambda a:struct.unpack('<Q',rd(h,a,8))[0]; b=q(g+0x1e0); me=q(b+0xb0+0x2240); step=0x10d0; print('copy',n)
    for w,p in [('me',me)]+[('+%d'%i,me+i*step) for i in range(1,5)]:
        o=rd(h,p,step); f=lambda a:round(struct.unpack_from('<f',o,a)[0],3); print('  %-3s'%w,'on',o[0x80],o[0x70c],'at',f(0x570),f(0x574),f(0x578),'size',f(0x540),'values',[[f(a+i*4) for i in range(4)] for a in (0x590,0x5a0,0x5c0,0x5d0)],'names',re.findall(rb'[a-zA-Z]{4,}',o)[:8])
