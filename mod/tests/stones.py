"""stones.py <seconds> <x> <z>: how strongly the mural stones within 8 m of x,z are lit in every test copy (highest value seen)."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; X, Z = float(sys.argv[2]), float(sys.argv[3]); C = {}
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
for n in range(1, 5):
    h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    b = struct.unpack('<Q', rd(h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1f0, 8))[0]
    C[n] = (h, [p for p in struct.unpack('<%dQ' % 2048, rd(h, b+0x38, 16384))[:struct.unpack('<I', rd(h, b+0x4038, 4))[0]] if p], {})
end = time.time()+float(sys.argv[1])
while time.time() < end:
    for n, (h, ps, m) in C.items():
        for p in ps:
            o = rd(h, p, 0xb0); x, y, z = struct.unpack_from('<3f', o, 0x90)
            if (x-X)**2+(z-Z)**2 < 64: v = struct.unpack_from('<2f', o, 0x40); w = m.setdefault((round(x, 1), round(z, 1)), [0, 0, 0, 0]); w[0] = max(w[0], v[0]); w[1] = max(w[1], v[1]); w[2:] = o[0xa0], o[0xa1]
    time.sleep(.02)
for n, (h, ps, m) in C.items(): print('copy', n, ' '.join('%s lit %.2f glow %.2f on %d off %d;' % (p, *v) for p, v in sorted(m.items())))
