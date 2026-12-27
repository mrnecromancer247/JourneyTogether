"""singshot.py [seconds]: all four sing (B held 1.8 s); meanwhile the sign above every traveller is measured on every copy and the game windows are photographed.
Prints for each copy and traveller the biggest sign seen and how long it lived; keeps the picture taken when most signs were lit (runtime/shots/sing.png)."""
import ctypes,re,struct,subprocess,sys,time
from ctypes import wintypes
from PIL import Image,ImageGrab
ctypes.windll.shcore.SetProcessDpiAwareness(2)
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
R='D:/DEV/JourneyTogether/runtime/'; U=ctypes.windll.user32
def rd(h,a,s): b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
C=[]; pids=[]
for n in '1234':
    pid=int(open(R+'pid'+n).read()); pids.append(pid); h=k.OpenProcess(0x10,False,pid); g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%s.log'%n,encoding='utf8',errors='replace').read())[-1],16)
    q=lambda a:struct.unpack('<Q',rd(h,a,8))[0]; b=q(g+0x1e0); C.append((h,q(b+0xb0+0x2240),b+0xb0+0x10))
rects=[]
@ctypes.WINFUNCTYPE(ctypes.c_bool,wintypes.HWND,wintypes.LPARAM)
def each(w,_):
    p=wintypes.DWORD(); U.GetWindowThreadProcessId(w,ctypes.byref(p)); r=wintypes.RECT()
    if p.value in pids and U.IsWindowVisible(w): U.GetWindowRect(w,ctypes.byref(r)); rects.append((r.left,r.top,r.right,r.bottom))
    return True
U.EnumWindows(each,0); rects=[r for r in rects if r[2]-r[0]>300]; box=(min(r[0] for r in rects),min(r[1] for r in rects),max(r[2] for r in rects),max(r[3] for r in rects))
pad=subprocess.Popen([sys.executable,'pad.py','1,2,3,4','B','1.8']); end=time.time()+float(sys.argv[1] if len(sys.argv)>1 else 6)
where={}; best={}; last={}; top=(-1,None); shots=0
while time.time()<end:
    lit=0
    for c,(h,me,at) in enumerate(C):
        for i in (0,1,2,3,4):
            z=abs(struct.unpack('<f',rd(h,me+i*0x10d0+0x540,4))[0]); live=(c,i) in last and last[c,i]!=z; last[c,i]=z; lit+=live and z>.4 # its size changes only while a song lives
            if live: b=best.setdefault((c,i),[0,time.time(),0]); b[0]=max(b[0],round(z,2)); b[1:1]=[]; where[c,i]=struct.unpack('<3f',rd(h,me+i*0x10d0+0x570,12)); b[2]=round(time.time()-b[1],1)
    if lit:
        raw=ImageGrab.grab(box,all_screens=True); shots+=1; im=Image.new('RGB',raw.size) # keep the game windows only, never the desktop around them
        for r in rects: p=(r[0]-box[0],r[1]-box[1],r[2]-box[0],r[3]-box[1]); im.paste(raw.crop(p),p[:2])
        if lit>top[0]: top=(lit,im)
    time.sleep(.03)
pad.wait()
T=[struct.unpack('<3f',rd(h,at,12)) for h,_,at in C]
for c in range(4):
    row=['-']*4
    for (cc,i),b in best.items():
        if cc==c: w=where[c,i]; n=min(range(4),key=lambda j:sum((w[a]-T[j][a])**2 for a in (0,2))); row[n]='size %.2f for %.1f s'%(b[0],b[2])
    print('on screen',c+1,'  '.join('traveller %d: %s'%(j+1,r) for j,r in enumerate(row)))
print('pictures',shots,'signs lit in the best one',top[0]); top[1] and top[1].save(R+'shots/sing.png')
