"""check4.py [seconds]: for every running test copy compare where the others are with where they really are."""
import ctypes,re,struct,sys,time,subprocess
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
out=subprocess.run(['powershell','-Command',"Get-Process | ? {$_.ProcessName -like 'Journey*'} | sort StartTime | % {$_.Id}"],capture_output=True,text=True).stdout.split()
R='D:/DEV/JourneyTogether/runtime/journey%d.log'; ID=76561200079896577
class C: pass
cs=[]
pids=[]
for n in range(1,5):
    try: t=open('D:/DEV/JourneyTogether/runtime/pid%d'%n).read().strip()
    except OSError: continue
    if t in out: pids.append((n,int(t)))
    else: print('copy',n,'is not running')
for n,pid in pids:
    c=C(); c.n=n; c.h=k.OpenProcess(0x10,False,pid); t=open(R%n,encoding='utf8',errors='replace').read()
    c.game=int(re.findall(r'game object ([0-9A-F]+)',t)[-1],16); c.d=[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]; c.t=t; cs.append(c)
def rd(c,a,s):
    b=ctypes.create_string_buffer(s); k.ReadProcessMemory(c.h,a,b,s,None); return b.raw
F=lambda b,o=0,n=3:struct.unpack_from('<%df'%n,b,o)
def view(c):
    barn=struct.unpack('<Q',rd(c,c.game+0x1e0,8))[0]; t=open(R%c.n,encoding='utf8',errors='replace').read(); v={}
    for i,d in enumerate(c.d):
        m=re.findall(r'slot %d (for (\d+)|released|appears|disappears)'%i,t); who=0; on=False
        for a,b in m:
            if b: who=int(b); on=False
            elif a=='released': who=0; on=False
            else: on=a=='appears'
        if who: v[who-ID+1]=('slot%d'%i if rd(c,d-0x146f0+0xa2,1)!=b'\0' else 'hidden',d) # asked from the figure itself: a change of level hides everybody without a line in the log
    fl=rd(c,barn+0xa0,5); g=re.findall(r'game link goes to (\d+)',t)
    if fl[2] and g: v[int(g[-1])-ID+1]=('game',barn+0x146f0)
    return barn,v
hist={}
end=time.time()+float(sys.argv[1] if len(sys.argv)>1 else 0); worst={}
views=[view(c) for c in cs]
while True:
    me={c.n:F(rd(c,b+0xc0,12)) for c,(b,_) in zip(cs,views)}
    for c,(b,v) in zip(cs,views):
        for w,(how,d) in v.items():
            p=F(rd(c,d+0x10,12)); hist.setdefault((c.n,w),[]).append(sum((x-y)**2 for x,y in zip(p,me.get(w,p)))**.5)
    if time.time()>=end: break
    time.sleep(.02)
for c,(b,v) in zip(cs,views):
    b,v=view(c); s=rd(c,b+0xb0,0x80)
    print('copy',c.n,'at',[round(x,1) for x in me[c.n]],'|',', '.join('sees %d via %s err mean %.2f max %.2f last %.2f'%(w,v[w][0],*(lambda h:(sum(h)/len(h),max(h),h[-1]))(hist.get((c.n,w),[-1]))) for w in sorted(v)))

if '-o' in sys.argv:
    I=lambda c,a:struct.unpack('<i',rd(c,a,4))[0]
    for c,(b,v) in zip(cs,views):
        b,v=view(c); at=struct.unpack('<Q',rd(c,c.game+0x108,8))[0]
        print('outfit copy',c.n,'me',I(c,b+0xb0+0x70),'game remote',I(c,b+0x146f0+0x70),I(c,b+0x146f0+0x14634),'a0..a4',rd(c,b+0xa0,5).hex(),'flag',rd(c,0x140000000+0x3c943c6,1).hex(),{w:(h,I(c,d+0x70),I(c,d+0x78)) for w,(h,d) in v.items()},'atlas4',rd(c,at+4*0x630+0x666d70,8).hex(),'atlas2',rd(c,at+2*0x630+0x666d70,8).hex())
