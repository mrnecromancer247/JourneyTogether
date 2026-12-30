"""stick.py <copy> <x> <y> <seconds>: push the stick and print what the game makes of it: stick (barn +30), in-the-air and seat bytes"""
import ctypes,re,struct,sys,time,mmap
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; n=int(sys.argv[1]); h=k.OpenProcess(0x10,False,int(open(R+'pid%d'%n).read()))
def rd(a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1],16); q=lambda a:struct.unpack('<Q',rd(a,8))[0]; b=q(g+0x1e0); c=q(g+0x1d8); e=q(g+0x40)
m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad'); m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',0,0,0,int(float(sys.argv[2])*32767),int(float(sys.argv[3])*32767),0,0); f=lambda a:tuple(round(v,2) for v in struct.unpack('<2f',rd(a,8)))
for i in range(5): time.sleep(float(sys.argv[4])/5); print('move',f(b+0x20),'barn+30',f(b+0x30),'raw game40+590',f(e+0x590),'dir control',f(b+0x1d00)[0])
m[(n-1)*12:n*12]=bytes(12)
