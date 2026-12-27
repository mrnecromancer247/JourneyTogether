"""whiteout.py <seconds> <name>: brightness (0..255) of all four windows several times a second while a level is left; stops 6 s after all have changed the level. Small frames of the bright moments: runtime/shots/<name>.png."""
import ctypes,ctypes.wintypes as W,sys,time,io,contextlib; sys.path.insert(0,'.')
from procmem import *; from PIL import Image,ImageStat
u=ctypes.WinDLL('user32'); g=ctypes.WinDLL('gdi32'); V=ctypes.c_void_p
for f in (u.GetWindowDC,g.CreateCompatibleDC,g.CreateCompatibleBitmap,g.SelectObject): f.restype=V
g.CreateCompatibleDC.argtypes=[V]; g.CreateCompatibleBitmap.argtypes=[V,ctypes.c_int,ctypes.c_int]; g.SelectObject.argtypes=[V]*2; u.PrintWindow.argtypes=[W.HWND,V,ctypes.c_uint]; g.GetDIBits.argtypes=[V,V,ctypes.c_uint,ctypes.c_uint,V,V,ctypes.c_uint]
S={}; pid={int(open(R+'pid%d'%n).read()):n for n in (1,2,3,4)}
@ctypes.WINFUNCTYPE(ctypes.c_bool,W.HWND,W.LPARAM)
def each(h,l):
    p=W.DWORD(); u.GetWindowThreadProcessId(h,ctypes.byref(p)); r=W.RECT(); u.GetWindowRect(h,ctypes.byref(r)); w,t=r.right-r.left,r.bottom-r.top
    if p.value in pid and u.IsWindowVisible(h) and w>600:
        dc=u.GetWindowDC(h); m=g.CreateCompatibleDC(dc); b=g.CreateCompatibleBitmap(dc,w,t); g.SelectObject(m,b); S[pid[p.value]]=(h,w,t,m,b,(ctypes.c_uint32*10)(40,w,2**32-t,1|32<<16,0,0,0,0,0,0),ctypes.create_string_buffer(w*t*4))
    return True
u.EnumWindows(each,0); c={n:C(n) for n in (1,2,3,4)}; lev=lambda n:c[n].rd(c[n].g+0x1c02f0,32).split(b'\0')[0].decode('latin1').replace('Level_','')
def shot(n):
    h,w,t,m,b,bi,buf=S[n]; u.PrintWindow(h,m,2); g.GetDIBits(m,b,0,t,buf,bi,0); return Image.frombuffer('RGB',(w,t),buf.raw,'raw','BGRX',0,1).crop((20,50,w-20,t-20)).resize((240,150))
T=time.time(); L0=lev(1); F=[]; done=0
while time.time()-T<float(sys.argv[1]) and not(done and time.time()-done>6):
    t=time.time()-T; I=[shot(n) for n in (1,2,3,4)]; l=[lev(n) for n in (1,2,3,4)]; F.append((t,I,[ImageStat.Stat(i.convert('L')).mean[0] for i in I],l))
    if not done and all(x!=L0 for x in l): done=time.time()
    time.sleep(.08)
hot=[i for i,f in enumerate(F) if f[3]!=[L0]*4 or max(f[2])>225]; a=max(0,(hot[0] if hot else len(F))-14); X=F[a:]
for f in X[::max(1,len(X)//45)]: print('%5.1f s'%f[0],' '.join('%d:%3.0f'%(n,b) for n,b in zip((1,2,3,4),f[2])),'' if f[3]==[L0]*4 else f[3])
P=X[::max(1,len(X)//12)][:12]; o=Image.new('RGB',(960,150*len(P)))
for y,f in enumerate(P): [o.paste(i,(x*240,y*150)) for x,i in enumerate(f[1])]
o.save(R+'shots/%s.png'%sys.argv[2])
