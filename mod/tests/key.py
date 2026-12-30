"""Send key presses to one test copy without touching the desktop focus: key.py <copy> <F1|UP|DOWN|ENTER|ESC> [...]"""
import ctypes, sys, time
from ctypes import wintypes as w
u = ctypes.WinDLL('user32'); pid = int(open('D:/DEV/JourneyTogether/runtime/pid' + sys.argv[1]).read()); found = []
@ctypes.WINFUNCTYPE(w.BOOL, w.HWND, w.LPARAM)
def each(h, _):
    p = w.DWORD(); u.GetWindowThreadProcessId(h, ctypes.byref(p))
    if p.value == pid and u.IsWindowVisible(h): found.append(h)
    return True
u.EnumWindows(each, 0); u.PostMessageA.argtypes = [w.HWND, w.UINT, w.WPARAM, w.LPARAM]
for k in sys.argv[2:]:
    v = dict(F1=0x70, UP=0x26, DOWN=0x28, LEFT=0x25, RIGHT=0x27, ENTER=0x0D, ESC=0x1B)[k.upper()]
    u.PostMessageA(found[0], 0x100, v, 1); time.sleep(0.1); u.PostMessageA(found[0], 0x101, v, 0xC0000001); time.sleep(0.15)
