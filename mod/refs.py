"""refs.py <seconds>: log every change of duneTexture (pointer, counter) in the running copies."""
import ctypes,struct,glob,sys,time
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
B=0x140000000; last={}; H={}; end=time.time()+float(sys.argv[1]); t0=time.strftime
while time.time()<end:
    for c in '1234':
        try: pid=int(open('D:/DEV/JourneyTogether/runtime/pid'+c).read())
        except Exception: continue
        if H.get(c,(0,))[0]!=pid: H[c]=(pid,k.OpenProcess(0x10,False,pid)); last.pop(c,0)
        h=H[c][1]
        def rd(a,n):
            b=ctypes.create_string_buffer(n); return b.raw if a and h and k.ReadProcessMemory(h,a,b,n,None) else None
        r=[]
        for g in (0x3ce2360,0x3ce2370):
            x=rd(B+g,16)
            if not x: r=None; break
            o,cb=struct.unpack('<QQ',x); n=rd(cb,4); r.append((hex(o),struct.unpack('<i',n)[0] if n else None))
        if r is None: continue
        if last.get(c)!=r: last[c]=r; n=time.time(); print(time.strftime('%H:%M:%S',time.localtime(n))+'.%03d'%(n%1*1000),c,r,flush=True)
    time.sleep(0.002)
