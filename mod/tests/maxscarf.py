"""maxscarf.py: scarf charge and longest possible scarf (+0x68, +0x6c..+0x74) of everybody in each running test copy."""
import ctypes, re, struct
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'
for n in range(1, 5):
    h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    q = lambda a: struct.unpack('<Q', rd(a, 8))[0]; g = int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16); b = q(g+0x1e0); s = q(g+0x1c0)
    print('copy', n, ' '.join('%s %s' % (w, struct.unpack('<2i', rd(d+0x68, 8))) for w, d in [('me', b+0xb0), ('pair', b+0x146f0)] + [('slot%d' % i, int(x, 16)) for i, x in enumerate(re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1])]), '| symbols taken', [i for i in range(struct.unpack('<I', rd(s+0x1010, 4))[0]) if rd(s+i*0x80+0x86, 1) == b'\0'])
