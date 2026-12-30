"""probes.py: the cloth contact probe (body, scarf) of every traveller in each running test copy."""
import ctypes, re, struct
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'
for n in range(1, 5):
    h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    q = lambda a: struct.unpack('<Q', rd(a, 8))[0]
    b = q(int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1e0); print('copy', n)
    for w, d in [('me', b+0xb0), ('pair', b+0x146f0)] + [('slot%d' % i, int(x, 16)) for i, x in enumerate(re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1])]:
        x = rd(d+0x22d0, 12); y = rd(d+0x5f10, 12); print('  %-6s on %d  body %s  scarf %s' % (w, rd(d+0x9b20, 1)[0], x.hex(' ', 4), y.hex(' ', 4)))
