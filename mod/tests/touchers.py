"""touchers.py [seconds]: how many cloths each traveller touches, as every running test copy sees it (largest number over the time)."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
for n in range(1, 5):
    try: h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    except OSError: continue
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16), [int(x, 16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]])
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
q = lambda h, a: struct.unpack('<Q', rd(h, a, 8))[0]
best = {}; end = time.time()+(float(sys.argv[1]) if len(sys.argv) > 1 else 2)
while time.time() < end:
    for n, (h, g, sh) in C.items():
        b = q(h, g+0x1e0)
        for name, d in [('me', b+0xb0), ('pair', b+0x146f0)]+[('slot%d' % i, s) for i, s in enumerate(sh)]:
            c = struct.unpack('<I', rd(h, d+0x22d8, 4))[0]; p = struct.unpack('<3f', rd(h, d+0x10, 12)); best[n, name] = (max(c, best.get((n, name), (0,))[0]), p)
    time.sleep(.02)
for n in C: print('copy %d: %s' % (n, '  '.join('%s %d at %.0f %.0f %.0f' % (name, c, *p) for (m, name), (c, p) in best.items() if m == n)))
