"""ground.py: which byte/dword of the traveller tells ground from air? Copy 1 stands, then falls from 25 m (twice); copy 2 may slide. Prints fields constant on the ground and different in the air."""
import ctypes, re, struct, subprocess, time, numpy as np
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; H = {}
def dude(n):
    if n not in H:
        h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read())); g = int(re.findall(r'game object ([0-9A-F]+)', open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read())[-1], 16)
        x = ctypes.create_string_buffer(8); k.ReadProcessMemory(h, g+0x1e0, x, 8, None); H[n] = (h, struct.unpack('<Q', x.raw)[0]+0xb0)
    h, a = H[n]; b = ctypes.create_string_buffer(0x2400); k.ReadProcessMemory(h, a, b, 0x2400, None); return np.frombuffer(b.raw, np.uint8)
def series(n, s): e = time.time()+s; o = []; [(o.append(dude(n)), time.sleep(.05)) for _ in iter(lambda: time.time() < e, False)]; return np.array(o)
y = lambda s: s[:, 0x14:0x18].copy().view('<f4')[:, 0]
slide = series(2, 1.5); print('copy 2 y', y(slide)[[0, -1]])
subprocess.run(['sh', 'tp.sh', '1', '126', '463', '900']); time.sleep(5); stand = series(1, 1.5); print('stand y', y(stand)[[0, -1]])
subprocess.run(['sh', 'tp.sh', '1', '126', '490', '900']); t = time.time()+4; f = []
while time.time() < t: f.append(dude(1)); time.sleep(.03)
f = np.array(f); v = f[:, 0x24:0x28].copy().view('<f4')[:, 0]; air = f[v < -2]; print('air samples', len(air), 'y', y(air)[[0, -1]] if len(air) else '')
for i in range(0x2400):
    s, a, l = stand[:, i], air[:, i], slide[:, i]
    if s.min() == s.max() and a.min() == a.max() and s[0] != a[0] and s[0] < 8 and a[0] < 8: print(hex(i), 'stand', s[0], 'air', a[0], 'slide', sorted(set(l.tolist()))[:4])
