"""songs.py [seconds]: list the songs (radius, owner kind) every running test copy knows, sampled over some time; also scarf charge."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
for n in range(1, 5):
    try: h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    except OSError: continue
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16))
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
q = lambda h, a: struct.unpack('<Q', rd(h, a, 8))[0]
seen = {n: {} for n in C}; scarf = {n: [] for n in C}; end = time.time()+(float(sys.argv[1]) if len(sys.argv) > 1 else 3)
while time.time() < end:
    for n, (h, g) in C.items():
        s = rd(h, q(h, g+0x1b8), 0x718); d = rd(h, q(h, g+0x1e0)+0xb0, 0x80)
        for i in range(16):
            o = 0x10+i*0x70
            if s[o+0x58]: seen[n][struct.unpack_from('<I', s, o+0x40)[0]] = ('mine' if s[o+0x3c] else "partner's" if s[o+0x3d] else 'level') + ' r%.1f at %.1f %.1f %.1f' % (struct.unpack_from('<f', s, o+0x30)[0], *struct.unpack_from('<3f', s, o+0x10))
        v = '%d' % struct.unpack_from('<i', d, 0x68) + ('*' if d[0x51] else '')
        if not scarf[n] or scarf[n][-1] != v: scarf[n].append(v)
    time.sleep(.03)
for n in C: print('copy %d songs: %s | scarf (* = charged by a song): %s' % (n, '; '.join(seen[n].values()) or 'none', ' '.join(scarf[n])))
