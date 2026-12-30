"""walkers.py <seconds> [step]: where every running test copy sees everybody (p = game partner, 0..2 = extras; - = hidden), every step seconds."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0))
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16), [int(x, 16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]])
at = lambda h, d: '%.0f,%.0f,%.0f' % struct.unpack('<3f', rd(h, d+0x10, 12))
t0 = time.time(); step = float(sys.argv[2]) if len(sys.argv) > 2 else 2
while time.time()-t0 < float(sys.argv[1]):
    print('%.0fs' % (time.time()-t0))
    for n, (h, g, sh) in C.items():
        b = struct.unpack('<Q', rd(h, g+0x1e0, 8))[0]; f = rd(h, b+0xa2, 3)
        print('  %d me %s p %s%s' % (n, at(h, b+0xb0), at(h, b+0x146f0) if f[0] else '-', ' taken over' if f[2] else ''), *('%d %s' % (i, at(h, d) if rd(h, d-0x146f0+0xa2, 1)[0] else '-') for i, d in enumerate(sh)))
    time.sleep(step)
