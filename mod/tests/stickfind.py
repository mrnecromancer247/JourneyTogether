"""stickfind.py <copy>: where the game keeps the stick: floats behind the game object that follow a left stick at (-.3,.8), (.8,.3) and rest."""
import ctypes, re, struct, sys, time, mmap, numpy as np
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; n = int(sys.argv[1]); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read()))
def rd(x, s): b = ctypes.create_string_buffer(s); return b.raw if k.ReadProcessMemory(h, x, b, s, None) else None
g = int(re.findall(r'game object ([0-9A-F]+)', open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read())[-1], 16)
ptr = {o: struct.unpack('<Q', rd(g+o, 8))[0] for o in range(0, 0x300, 8)}; ptr = {o: p for o, p in ptr.items() if 0x10000 < p < 1 << 47 and rd(p, 0x40)}
m = mmap.mmap(-1, 48, tagname='Local\\JourneyTogether.pad')
def stick(x, y): m[(n-1)*12:n*12] = struct.pack('<HBBhhhh', 0, 0, 0, int(x*32767), int(y*32767), 0, 0); time.sleep(.35)
def snap():
    o = {}
    for a, p in ptr.items():
        parts = [rd(p+i, 0x1000) or bytes(0x1000) for i in range(0, 0x3000, 0x1000)]; o[a] = np.frombuffer(b''.join(parts), np.float32)
    return o
stick(.5, .5); stick(0, 0); time.sleep(1); r0 = snap(); stick(-.3, .8); a = snap(); stick(.8, .3); b = snap(); stick(0, 0); time.sleep(.5); r1 = snap()
np.seterr(all='ignore')
for o in ptr:
    ok = (np.abs(r0[o]) < 1e-3) & (np.abs(r1[o]) < 1e-3) & ((np.abs(a[o]) > .15) & (np.abs(a[o]) < 1.5) | (np.abs(b[o]) > .15) & (np.abs(b[o]) < 1.5))
    for i in np.nonzero(ok)[0][:12]: print('game+%x -> +%x  %.3f  %.3f' % (o, i*4, a[o][i], b[o][i]))
