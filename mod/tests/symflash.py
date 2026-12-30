"""symflash.py <copy> <x> <y> <z> [walk]: that copy goes onto a scarf symbol; the others' windows are photographed in a series (runtime/shots/flash.png: brightest change per copy)."""
import sys,subprocess,time,ctypes; sys.path.insert(0,'.')
from procmem import *; from PIL import Image,ImageChops,ImageStat
ctypes.windll.shcore.SetProcessDpiAwareness(2); U=ctypes.windll.user32; G=ctypes.windll.gdi32; R4={}
for f_ in (U.GetDC,G.CreateCompatibleDC,G.CreateCompatibleBitmap): f_.restype=ctypes.c_void_p
def grab(w): # the window itself, also when others cover it
    r=wintypes.RECT(); U.GetClientRect(w,ctypes.byref(r)); W,H=r.right,r.bottom; d=U.GetDC(None); m=G.CreateCompatibleDC(ctypes.c_void_p(d)); b=G.CreateCompatibleBitmap(ctypes.c_void_p(d),W,H); m_,b_,d_=map(ctypes.c_void_p,(m,b,d))
    o=G.SelectObject; o.restype=ctypes.c_void_p; old=o(m_,b_); U.PrintWindow(ctypes.c_void_p(w),m_,3); h=struct.pack('<IiiHHIIiiII',40,W,-H,1,32,0,0,0,0,0,0); x=ctypes.create_string_buffer(W*H*4)
    G.SelectObject(m_,ctypes.c_void_p(old)); G.GetDIBits(m_,b_,0,H,x,h,0); G.DeleteObject(b_); G.DeleteDC(m_); U.ReleaseDC(None,d_); return Image.frombuffer('RGB',(W,H),x,'raw','BGRX',0,1)
pid={int(open(R+'pid%d'%n).read()):n for n in (1,2,3,4)}
@ctypes.WINFUNCTYPE(ctypes.c_bool,wintypes.HWND,wintypes.LPARAM)
def each(w,_):
    p=wintypes.DWORD(); U.GetWindowThreadProcessId(w,ctypes.byref(p)); r=wintypes.RECT()
    if p.value in pid and U.IsWindowVisible(w):
        U.GetClientRect(w,ctypes.byref(r))
        if r.right>300: R4[pid[p.value]]=w
    return True
U.EnumWindows(each,0); shot=lambda n:grab(R4[n]).resize((640,360))
base={n:shot(n) for n in R4}; best={n:(0,base[n]) for n in R4}
subprocess.Popen([sys.executable,'seek.py',sys.argv[1],sys.argv[2],sys.argv[4],'.3','8'] if 'walk' in sys.argv else [sys.executable,'put.py',sys.argv[1]]+sys.argv[2:5]); t=time.time(); found=lambda:open(R+'journey%s.log'%sys.argv[1],encoding='utf8',errors='replace').read().count(' found'); n0=found(); hit=0
while time.time()-t<10 and not(hit and time.time()-hit>1.6):
    if not hit and found()>n0: hit=time.time(); base={n:shot(n) for n in R4}; best={n:(0,base[n]) for n in R4}
    for n in R4 if hit else ():
        i=shot(n); d=sum(ImageStat.Stat(ImageChops.difference(i,base[n])).mean)
        if d>best[n][0]: best[n]=(d,i)
o=Image.new('RGB',(1280,720))
for n in R4: o.paste(best[n][1],((n-1)%2*640,(n-1)//2*360))
o.save(R+'shots/flash.png'); print({n:round(v[0],1) for n,v in best.items()})
