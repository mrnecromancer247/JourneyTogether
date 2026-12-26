"""glow.py: body glow, touch charge and scarf of every traveller as each running test copy sees them."""
import ctypes, re, struct, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; ID = 76561200079896576
for n in range(1, 5):
    try: h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    except OSError: continue
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    f = lambda a: struct.unpack('<f', rd(a, 4))[0]; i = lambda a: struct.unpack('<i', rd(a, 4))[0]
    barn = struct.unpack('<Q', rd(int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1e0, 8))[0]; a = rd(barn+0xa0, 5)
    who = {}
    for s, d in enumerate(re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]):
        m = re.findall(r'slot %d (for (\d+)|released)' % s, t)
        if m and m[-1][1]: who['slot%d=%d' % (s, int(m[-1][1])-ID)] = int(d, 16)
    if a[2] or a[4]: who['pair=%d' % (int(re.findall(r'game link goes to (\d+)', t)[-1])-ID)] = barn+0x146f0
    me = struct.unpack('<3f', rd(barn+0xc0, 12))
    print('copy %d' % n)
    for w, d in [('me', barn+0xb0)] + sorted(who.items(), key=lambda x: x[0][-1]):
        p = struct.unpack('<3f', rd(d+0x10, 12)); print('  %-8s dist %5.1f  glow %.2f target %.2f  touch f8 %.2f  scarf %d/%d (+%.2f)  shout %.2f  link %d%d' % (w, sum((x-y)**2 for x, y in zip(me, p))**.5, f(d+0x144c), f(d+0x1448), f(d+0xf8), i(d+0x68), i(d+0x6c), f(d+0x1c3c), f(d+0x60), *rd(d+0x50, 2)))
