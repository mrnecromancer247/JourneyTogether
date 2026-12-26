"""luapool.py: usage of the game's Lua memory blocks in every running copy."""
import ctypes,struct,glob
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
for f in sorted(glob.glob('D:/DEV/JourneyTogether/runtime/pid[1-4]')):
    h=k.OpenProcess(0x10,False,int(open(f).read()))
    def rd(a,n): b=ctypes.create_string_buffer(n); return b.raw if h and k.ReadProcessMemory(h,a,b,n,None) else None
    r=rd(0x143ce26f0,16)
    if not r: continue
    b,e=struct.unpack('<QQ',r); print(f[-4:],' '.join('%d:%d/%d'%(x[2],x[15],x[3]) for x in (struct.unpack('<16I',rd(a,64)) for a in range(b,e,64))))
