"""poke.py <copy> <scarf>: test only: set own scarf charge of one running test copy, then print how it recovers for 6 s."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p
for f in (k.ReadProcessMemory, k.WriteProcessMemory): f.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; n = sys.argv[1]
h = k.OpenProcess(0x38, False, int(open(R+'pid'+n).read())); t = open(R+'journey%s.log' % n, encoding='utf8', errors='replace').read()
def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
barn = struct.unpack('<Q', rd(int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1e0, 8))[0]; me = barn+0xb0
k.WriteProcessMemory(h, me+0x68, struct.pack('<i', int(sys.argv[2])), 4, None); out = []
for _ in range(20):
    out.append('%d/%d f8=%.2f 50=%d%d' % (*struct.unpack('<2i', rd(me+0x68, 8)), struct.unpack('<f', rd(me+0xf8, 4))[0], *rd(me+0x50, 2))); time.sleep(.3)
print('copy', n, '|', ' | '.join(o for i, o in enumerate(out) if not i or o != out[i-1]))
