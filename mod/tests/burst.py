"""burst.py <copy> <name> [frames] [gap] [x0 y0 x1 y1]: quick series of pictures of one test copy's window, 0..1 parts of it cut out and put into runtime/shots/<name>.png, to see movement."""
import ctypes, ctypes.wintypes as W, sys, time
from PIL import Image
u = ctypes.WinDLL('user32'); g = ctypes.WinDLL('gdi32'); R = 'D:/DEV/JourneyTogether/runtime/'; pid = int(open(R+'pid'+sys.argv[1]).read()); H = []
for f in (u.GetWindowDC, g.CreateCompatibleDC, g.CreateCompatibleBitmap, g.SelectObject): f.restype = ctypes.c_void_p
g.CreateCompatibleDC.argtypes = [ctypes.c_void_p]; g.CreateCompatibleBitmap.argtypes = [ctypes.c_void_p, ctypes.c_int, ctypes.c_int]; g.SelectObject.argtypes = [ctypes.c_void_p]*2; u.PrintWindow.argtypes = [W.HWND, ctypes.c_void_p, ctypes.c_uint]
g.GetDIBits.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint, ctypes.c_uint, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_uint]
@ctypes.WINFUNCTYPE(ctypes.c_bool, W.HWND, W.LPARAM)
def each(h, l):
    p = W.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p)); r = W.RECT(); u.GetWindowRect(h, ctypes.byref(r))
    if p.value == pid and u.IsWindowVisible(h) and r.right-r.left > 600: H.append((h, r.right-r.left, r.bottom-r.top))
    return True
u.EnumWindows(each, 0); h, w, t = H[0]; N = int(sys.argv[3]) if len(sys.argv) > 3 else 8; gap = float(sys.argv[4]) if len(sys.argv) > 4 else .1
box = [float(x) for x in sys.argv[5:9]] or [0, 0, 1, 1]; dc = u.GetWindowDC(h); m = g.CreateCompatibleDC(dc); b = g.CreateCompatibleBitmap(dc, w, t); g.SelectObject(m, b); P = []
bi = (ctypes.c_uint32*10)(40, w, 2**32-t, 1 | 32 << 16, 0, 0, 0, 0, 0, 0); buf = ctypes.create_string_buffer(w*t*4)
for i in range(N):
    e = time.time()+gap; u.PrintWindow(h, m, 2); g.GetDIBits(m, b, 0, t, buf, bi, 0); P.append(Image.frombuffer('RGB', (w, t), buf.raw, 'raw', 'BGRX', 0, 1).crop((int(box[0]*w), int(box[1]*t), int(box[2]*w), int(box[3]*t)))); time.sleep(max(0, e-time.time()))
c = 2 if P[0].width > 500 else 4; o = Image.new('RGB', (P[0].width*c, P[0].height*((N+c-1)//c)))
for i, p in enumerate(P): o.paste(p, (i % c*p.width, i//c*p.height))
if o.width > 1600: o = o.resize((1600, o.height*1600//o.width))
o.save(R+'shots/%s.png' % sys.argv[2])
