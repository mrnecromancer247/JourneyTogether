"""cold.py [seconds] [set=<value>]: coldness (0 warm .. 1 frozen) of every traveller as each running test copy shows it, with the value received from its owner; once a second."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
def rd(h, a, s): x = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, x, s, None); return x.raw
def f(h, a): return struct.unpack('<f', rd(h, a, 4))[0]
def q(h, a): return struct.unpack('<Q', rd(h, a, 8))[0]
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); g = int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)
    who = dict(re.findall(r'slot (\d) for \d+(\d)\b', t)); s = re.findall(r'players created: (\w+) (\w+) (\w+)', t); C[n] = (h, g, q(h, g+0x1e0), [int(x, 16) for x in s[-1]] if s else [], {int(a): (int(b)-6)%10 for a, b in who.items()})
k.OpenProcess.argtypes = [ctypes.c_uint, ctypes.c_bool, ctypes.c_uint]; k.WriteProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
for a in sys.argv[2:]:
    if a.startswith('set='):
        for n, (h, g, b, *_) in C.items():
            e = q(h, q(h, g+0x240)+8)
            while e and q(h, e)&0xffff != 0x8ce0: e = q(h, e+8)
            w = k.OpenProcess(0x38, False, int(open(R+'pid%d' % n).read())); v = ctypes.create_string_buffer(struct.pack('<f', float(a[4:])), 4)
            if e: k.WriteProcessMemory(w, e+0x1c, v, 4, None); k.WriteProcessMemory(w, e+0x30, v, 4, None)
end = time.time()+float(sys.argv[1] if len(sys.argv) > 1 else 0)
while 1:
    for n, (h, g, b, sl, who) in C.items():
        e = q(h, q(h, g+0x240)+8)
        while e and q(h, e)&0xffff != 0x8ce0: e = q(h, e+8)
        m = struct.unpack('<10f', rd(h, e+0x10, 40)) if e else (0,)*10
        o = 'copy %d me %.3f | rate %.4f max %.2f min %.2f | pair %.3f (got %.3f)' % (n, f(h, b+0x110), m[0], m[1], m[2], f(h, b+0x14750), f(h, b+0x28d80))
        for i, d in enumerate(sl):
            if rd(h, d-0x146f0+0xa2, 1)[0]: o += ' | %s %.3f (got %.3f)' % (who.get(i, '?'), f(h, d+0x60), f(h, d-0x146f0+0x28d80))
        print(o)
    print()
    if time.time() >= end: break
    time.sleep(1)
