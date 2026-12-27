"""posewatch.py <seconds>: every change of the one-off animations (tracks) and of the number sent for them (dude +0x78, for others the received one), with the time, on every screen."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0))
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16), [int(x, 16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]])
t0 = time.time(); OLD = {}
while time.time()-t0 < float(sys.argv[1]):
    for n, (h, g, sh) in C.items():
        b = struct.unpack('<Q', rd(h, g+0x1e0, 8))[0]
        if not b: continue
        for name, d, v in [('me', b+0xb0, b+0xb0+0x78), ('p', b+0x146f0, b+0x28d98)]+[(str(i), x, x-0x146f0+0x28d98) for i, x in enumerate(sh)]:
            if name != 'me' and not rd(h, (b if name == 'p' else d-0x146f0)+0xa2, 1)[0]: st = 'absent'
            else:
                m = rd(h, d+0xa390+0x64a8, 0x280); num, seen = struct.unpack('<HH', rd(h, v, 4)), struct.unpack('<H', rd(h, d+0x10ac2, 2))[0]
                e = [struct.unpack_from('<Q', m, i*0x28)[0] for i in range(16) if m[i*0x28+0x25]]
                st = 'count %d number 0x%x seen %d plays %s' % (num+(seen, [rd(h, x+0x28, 24).split(b'\0')[0].decode('latin1') for x in e if x]))
            if OLD.get((n, name)) != st: OLD[n, name] = st; print('%5.2f copy %d %-2s lvl %d %s' % (time.time()-t0, n, name, struct.unpack('<i', rd(h, b+0x14, 4))[0], st))
    time.sleep(.01)
