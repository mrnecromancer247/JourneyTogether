"""params.py: list the game's global texture parameters and the reference counters of what they point at."""
import ctypes,struct,glob
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
B=0x140000000
for f in sorted(glob.glob('D:/DEV/JourneyTogether/runtime/pid[1-4]'))[:4]:
    h=k.OpenProcess(0x10,False,int(open(f).read()))
    if not h: continue
    def rd(a,n):
        b=ctypes.create_string_buffer(n); return b.raw if a and k.ReadProcessMemory(h,a,b,n,None) else None
    q=lambda a:(lambda r:struct.unpack('<Q',r)[0] if r else 0)(rd(a,8)); i=lambda a:(lambda r:struct.unpack('<i',r)[0] if r else None)(rd(a,4))
    n=q(B+0x40519a0); print('==',f[-4:]); c=0
    while n and c<200:
        c+=1; t=i(n+0x20)
        if t==0x34:
            v=q(n+0x28); o,cb=q(v),q(v+8); nm=''
            for off in (8,0x10): 
                r=rd(q(n+off),40)
                if r and r.split(b'\0')[0].isalnum(): nm=r.split(b'\0')[0].decode()
            print('  ',hex(n),nm,'value at',hex(v),'obj',hex(o),'counter',hex(cb),i(cb),i(cb+4) if cb else '')
        n=q(n)
