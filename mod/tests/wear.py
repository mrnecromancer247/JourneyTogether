"""wear.py t1 t2 t3 t4: give the player of every copy an outfit (0..3 red, 4..6 white, - leaves it); then show what everybody sees."""
import sys,time; want=sys.argv[1:]; sys.argv=[sys.argv[0],'0.05']
exec(open('check4.py').read().split("if '-o' in sys.argv")[0])
k32=ctypes.WinDLL('kernel32'); k32.OpenProcess.restype=ctypes.c_void_p; k32.WriteProcessMemory.argtypes=[ctypes.c_void_p,ctypes.c_void_p,ctypes.c_void_p,ctypes.c_size_t,ctypes.c_void_p]
I=lambda c,a:struct.unpack('<i',rd(c,a,4))[0]
for c,(b,v),x in zip(cs,views,want):
    if x!='-':
        h=k32.OpenProcess(0x38,False,int(open('D:/DEV/JourneyTogether/runtime/pid%s'%c.n).read())); print('copy',c.n,'set',x,bool(k32.WriteProcessMemory(h,b+0xb0+0x70,struct.pack('<i',int(x)),4,None)))
time.sleep(1.5)
for c,(b,v) in zip(cs,views): print('copy',c.n,'me',I(c,b+0xb0+0x70),'game partner',I(c,b+0x146f0+0x70),'slots',[I(c,x+0x70) for x in c.d],{w:h for w,(h,_) in v.items()})
