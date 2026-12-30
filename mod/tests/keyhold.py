"""keyhold.py <copy> <keys, e.g. W or SD or space> <seconds> [slots]: hold keyboard keys in one test copy (writes the game's own table of pressed keys, 0x3c47b60), no focus needed"""
import ctypes,re,struct,sys,time
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p
for f in ('ReadProcessMemory','WriteProcessMemory'): getattr(k,f).argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; n=int(sys.argv[1]); h=k.OpenProcess(0x38,False,int(open(R+'pid%d'%n).read())); T=0x140000000+0x3c47b60
def rd(a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
def key(v,on): k.WriteProcessMemory(h,T+v*8,struct.pack('<Q',0x10001 if on else 0),8,None)
g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1],16); I=struct.unpack('<Q',rd(g+0x40,8))[0]; B=struct.unpack('<Q',rd(g+0x1e0,8))[0]
V=[0x20] if sys.argv[2]=='space' else [ord(c) for c in sys.argv[2]]; a=rd(I,0xa10)
for v in V: key(v,1)
time.sleep(float(sys.argv[3])); b=rd(I,0xa10); s=struct.unpack('<2f',rd(B+0x30,8))
for v in V: key(v,0)
print('traveller stick',s)
if len(sys.argv)>4:
    for o in range(0,0xa10,4):
        if a[o:o+4]!=b[o:o+4]: print('+%x'%o,a[o:o+4].hex(),b[o:o+4].hex())
