"""fishlift.py <copy> <x> <y> <z> [seconds]: test copy <copy> waits with an empty scarf at a place where the Desert's companions lift travellers; state and target of both companions, height and scarf in all copies."""
import gzip,re,sys,time,subprocess as S; from procmem import *; from els import ptrs
n,x,y,z=int(sys.argv[1]),*sys.argv[2:5]; sec=float(sys.argv[5]) if len(sys.argv)>5 else 45
t=gzip.decompress(open('../../test/Data/Scripts/Level_Desert/__TriggerInstances.lua.gz','rb').read()).decode('latin1')
E={m[1]:m[2] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "[^"]*(Crea_DogFish(?:3_G1|8_G))"',t)}; P={c:C(c) for c in (1,2,3,4)}; A={c:ptrs(c,E) for c in P}
for c in P: S.run(['sh','tp.sh',str(c),str(float(x)+(0 if c==n else 6+3*c)),y,z])
for c in P:
    k=P[c]; w=ctypes.windll.kernel32; h=ctypes.c_void_p(w.OpenProcess(0x28,False,int(open(R+'pid%d'%c).read()))); w.WriteProcessMemory(h,ctypes.c_void_p(k.barn+0xb0+0x68),struct.pack('<i',0),4,None)
old={}; end=time.time()+sec; top={c:-1e9 for c in P}; low={c:1e9 for c in P}; scarf={c:[] for c in P}; t0=time.time()
while time.time()<end:
    for c,k in P.items():
        h=k.f(k.barn+0xc4)[0]; q=struct.unpack('<i',k.rd(k.barn+0xb0+0x68,4))[0]
        if time.time()-t0>4: top[c]=max(top[c],h); low[c]=min(low[c],h)
        if not scarf[c] or scarf[c][-1]!=q: scarf[c].append(q)
        for i,a in A[c].items():
            st=k.q(a+0x98); v=(struct.unpack('<i',k.rd(st+0xcc,4))[0],k.rd(st+0x23c,1)[0])
            if old.get((c,i))!=v: print('%5.1f copy %d %s state %d about me %d'%(time.time()-t0,c,E[i],*v),flush=True)
            old[c,i]=v
    time.sleep(.05)
for c in P: print('copy %d: height %.1f..%.1f scarf %s'%(c,low[c],top[c],scarf[c][:14]))
