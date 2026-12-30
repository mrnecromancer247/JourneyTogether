"""mmstate.py: the game's own matchmaker in each running test copy (flags as used in console.cpp SyncRoom)."""
import ctypes, re, struct
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'
for n in '1234':
    try: h = k.OpenProcess(0x10, False, int(open(R+'pid'+n).read()))
    except OSError: continue
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    q = lambda a: struct.unpack('<Q', rd(a, 8))[0]
    g = int(re.findall(r'game object ([0-9A-F]+)', open(R+'journey%s.log' % n, encoding='utf8', errors='replace').read())[-1], 16)
    m = q(g+0x180); barn = q(g+0x1e0)
    print(n, 'lobby %x' % q(m+0x30), 'pending/in/busy', rd(m+0x41e, 3).hex(' '), '| 400..440', rd(m+0x400, 0x40).hex(' ', 4), '| barn a0', rd(barn+0xa0, 5).hex(' '))
