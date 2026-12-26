"""hosts.py: who is the host of the game's own pair in every running test copy (player barn +8, matchmaker +0x11db3..5)."""
import ctypes, re, struct
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'
for n in range(1, 5):
    try: h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    except OSError: continue
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    q = lambda a: struct.unpack('<Q', rd(a, 8))[0]; g = int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16); b = q(g+0x1e0); m = q(g+0x180)
    print('copy %d: linked %d, host %d, matchmaker %s' % (n, rd(b+0xa2, 1)[0], rd(b+8, 1)[0], rd(m+0x11db0, 8).hex(' ')))
