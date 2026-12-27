"""lit.py <seconds> <x> <z> [r]: which signed stones near a place are alight in every running copy: the pattern (one mark per stone) must be the same on all screens."""
import ctypes,re,struct,sys,time
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; X,Z=map(float,sys.argv[2:4]); r=float(sys.argv[4]) if len(sys.argv)>4 else 8
def rd(h,a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
C={}
for n in '1234':
    h=k.OpenProcess(0x10,False,int(open(R+'pid'+n).read())); g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%s.log'%n,encoding='utf8',errors='replace').read())[-1],16)
    b=struct.unpack('<Q',rd(h,g+0x1f0,8))[0]; c=struct.unpack('<I',rd(h,b+0x4038,4))[0]; S=[]
    for p in struct.unpack('<%dQ'%c,rd(h,b+0x38,8*c)):
        if p:
            o=rd(h,p,0xb0); x,y,z=struct.unpack_from('<3f',o,0x90)
            if (x-X)**2+(z-Z)**2<r*r and o[0xa0]: S.append(((round(x,1),round(z,1)),p))
    C[n]=(h,sorted(S))
print('stones',[s[0] for s in C['1'][1]]); same=tot=0; end=time.time()+float(sys.argv[1]); last=None
while time.time()<end:
    P={n:''.join('#' if v>.5 else '+' if v>.05 else '.' for v in (struct.unpack('<f',rd(h,p+0x44,4))[0] for _,p in S)) for n,(h,S) in C.items()}
    tot+=1; same+=len({v.replace('+','#') for v in P.values()})==1
    if P!=last: print('%.1f'%(end-time.time()),P); last=P
    time.sleep(.25)
print('same on all four screens in',same,'of',tot,'moments')
