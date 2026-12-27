"""slots.py <copy>: the action slots behind game+0x40 (0xa0 bytes each) at rest and with the stick pushed"""
import ctypes,re,struct,sys,time,mmap
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; n=int(sys.argv[1]); h=k.OpenProcess(0x10,False,int(open(R+'pid%d'%n).read()))
def rd(a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1],16); I=struct.unpack('<Q',rd(g+0x40,8))[0]
m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad'); a=rd(I,0x1000); m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',0,0,0,0,-32767,0,0); time.sleep(.4); b=rd(I,0x1000); m[(n-1)*12:n*12]=bytes(12)
for o in range(0,0x1000,16):
    if any(a[o:o+16]) or any(b[o:o+16]): print('+%x'%o,a[o:o+16].hex(' ',4),'|' ,b[o:o+16].hex(' ',4) if a[o:o+16]!=b[o:o+16] else '')
