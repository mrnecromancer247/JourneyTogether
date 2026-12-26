"""menutest.py <copy>: the traveller must stand still while the menu is open and walk when it is closed."""
import ctypes, math, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
n = sys.argv[1]; R = 'D:/DEV/JourneyTogether/runtime/'; h = k.OpenProcess(0x10, False, int(open(R+'pid'+n).read()))
log = lambda: open(R+'journey%s.log' % n, encoding='utf8', errors='replace').read()
def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
barn = struct.unpack('<Q', rd(int(re.findall(r'game object ([0-9A-F]+)', log())[-1], 16)+0x1e0, 8))[0]
OFF = 0x10
pos = lambda: struct.unpack('<3f', rd(barn+0xb0+OFF, 12))
pad = lambda *a: subprocess.run([sys.executable, 'pad.py', n, *a])
def is_open(): m = re.findall(r'\[menu\] (open|closed)', log()); return bool(m) and m[-1] == 'open'
def walk(): # against the same time without input: travellers may slide down a dune by themselves
    time.sleep(1.5); a = pos(); time.sleep(1.6); b = pos(); pad('NONE', '1.5', '0.9', '0.1'); return '%.2f m by itself, %.2f m with the stick' % (math.dist(a, b), math.dist(b, pos()))
def toggle(): pad('LS+RS', '0.15'); time.sleep(.5)
if "walk" in sys.argv: print(n, "menu open:", is_open(), walk()); sys.exit()
if not is_open(): toggle()
print('open  :', is_open(), walk()); toggle()
print('closed:', not is_open(), walk())
