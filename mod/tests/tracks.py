"""tracks.py: one-off animations (sitting, looking back...) that hold every traveller right now, on every screen: 16 tracks from DudeAnimationBarn +0x64a8, 0x28 bytes each: entry, ..., weight +0x14, playing +0x25."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0))
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16), [int(x, 16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]])
for n, (h, g, sh) in C.items():
    b = struct.unpack('<Q', rd(h, g+0x1e0, 8))[0]
    for name, d in [('me', b+0xb0), ('p', b+0x146f0)]+[(str(i), x) for i, x in enumerate(sh)]:
        if name != 'me' and not rd(h, (b if name == 'p' else d-0x146f0)+0xa2, 1)[0]: continue
        a = d+0xa390; m = rd(h, a+0x64a8, 0x280); o = []
        for i in range(16):
            t = m[i*0x28:i*0x28+0x28]; e = struct.unpack_from('<Q', t)[0]
            if t[0x25] and e: o.append('%s %s flags %s' % (rd(h, e+0x28, 24).split(b'\0')[0].decode('latin1'), ' '.join('%.2f' % x for x in struct.unpack_from('<7f', t, 8)), t[0x24:0x28].hex()))
        q = struct.unpack('<I', rd(h, a+0x6734, 4))[0]; print(n, name, '| queue', q, '|', '; '.join(o) or '-', '| last', [rd(h, a+0x6738+64*i, 24).split(b'\0')[0].decode('latin1') for i in range(min(q, 3))], rd(h, a+0x9998, 8).hex())
