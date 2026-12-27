import ctypes,re,struct
from ctypes import wintypes
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'
ps=ctypes.WinDLL('psapi'); ps.EnumProcessModules.argtypes=[ctypes.c_void_p,ctypes.c_void_p,wintypes.DWORD,ctypes.c_void_p]
class C:
    def __init__(s,n):
        s.h=k.OpenProcess(0x410,False,int(open(R+'pid%d'%n).read())); t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read()
        s.g=int(re.findall(r'game object ([0-9A-F]+)',t)[-1],16); a=(ctypes.c_void_p*1)(); ps.EnumProcessModules(s.h,a,8,ctypes.byref(wintypes.DWORD())); s.b=a[0]; s.barn=s.q(s.g+0x1e0)
    def rd(s,a,n): b=ctypes.create_string_buffer(n); k.ReadProcessMemory(s.h,a,b,n,None); return b.raw
    def q(s,a): return struct.unpack('<Q',s.rd(a,8))[0]
    def f(s,a,n=1): return struct.unpack('<%df'%n,s.rd(a,4*n))
