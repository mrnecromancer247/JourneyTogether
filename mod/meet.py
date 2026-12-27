"""meet.py <a> <b> [distance]: put traveller b right beside traveller a (default 0.35 m), correcting for where a teleport lands; prints the distance reached."""
import ctypes, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; a, b = sys.argv[1:3]; want = float(sys.argv[3]) if len(sys.argv) > 3 else .35
def pos(n):
    t = open(R+'journey%s.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%s' % n).read())); x = ctypes.create_string_buffer(12)
    k.ReadProcessMemory(h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1e0, x, 8, None); k.ReadProcessMemory(h, struct.unpack('<Q', x.raw[:8])[0]+0xc0, x, 12, None); return struct.unpack('<3f', x.raw)
off = [0, 0]
for i in range(5):
    p = pos(a); t = (p[0]+want-off[0], p[1]+.6, p[2]-off[1]); subprocess.run(['sh', 'tp.sh', b, *('%.2f' % v for v in t)]); time.sleep(1.2); q = pos(b); p = pos(a)
    d = ((p[0]-q[0])**2+(p[2]-q[2])**2)**.5
    if d < want+.25: break
    off = [q[0]-t[0], q[2]-t[2]]
print('%s and %s: %.2f m apart' % (a, b, d))
