"""walk.py <copy> <x> <z> [near] [seconds] [jump]: walk a test copy to a place on foot; learns where the camera looks from how the traveller really moves."""
import ctypes,math,mmap,re,struct,sys,time
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
n=int(sys.argv[1]); X,Z=map(float,sys.argv[2:4]); near=float(sys.argv[4]) if len(sys.argv)>4 else .5; end=time.time()+(float(sys.argv[5]) if len(sys.argv)>5 else 12); R='D:/DEV/JourneyTogether/runtime/'
h=k.OpenProcess(0x10,False,int(open(R+'pid%d'%n).read())); g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1],16)
def rd(a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
d=struct.unpack('<Q',rd(g+0x1e0,8))[0]+0xb0; pos=lambda:struct.unpack('<3f',rd(d+0x10,12)); m=mmap.mmap(-1,48,tagname='Local\\JourneyTogether.pad')
def stick(x,y): m[(n-1)*12:n*12]=struct.pack('<HBBhhhh',0x1000 if len(sys.argv)>6 and (x or y) and time.time()%1.2<.7 else 0,0,0,int(x*32767),int(y*32767),0,0)
F=R+'heading%d'%n
try: off=float(open(F).read()) if time.time()-__import__('os').path.getmtime(F)<120 else None # the camera direction learnt a moment ago: the first step must not go astray on a bridge
except OSError: off=None
known=off is not None; off=off or 0; p=pos()  # world heading = stick angle + off; angle 0: stick forward, world +z; stick right = world -x
try:
    while time.time()<end:
        dx,dz=X-p[0],Z-p[2]; far=math.hypot(dx,dz)
        if far<near: break
        a=math.atan2(-dx,dz)-off; s=(1 if far>1.5 else .6) if known else .65; stick(s*math.sin(a),s*math.cos(a)); time.sleep(.2); q=pos(); mx,mz=q[0]-p[0],q[2]-p[2]
        if math.hypot(mx,mz)>.15: e=math.atan2(-mx,mz)-a-off; off+=(.5 if known else 1)*math.atan2(math.sin(e),math.cos(e)); known=True
        p=q
finally: stick(0,0); known and open(F,'w').write(str(off))
print('copy',n,'at',[round(v,1) for v in pos()],'left to go %.1f'%math.hypot(X-pos()[0],Z-pos()[2]))
