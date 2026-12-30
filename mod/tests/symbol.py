"""symbol.py <copy>: put a test copy exactly on each scarf symbol (live place) and tell which copies see it taken and whose scarf grew."""
import ctypes, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; n = int(sys.argv[1]); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read()))
def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
q = lambda a: struct.unpack('<Q', rd(a, 8))[0]; f3 = lambda a: struct.unpack('<3f', rd(a, 12))
g = int(re.findall(r'game object ([0-9A-F]+)', open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read())[-1], 16); s = q(g+0x1c0); me = q(g+0x1e0)+0xb0
run = lambda *a: subprocess.run(a, capture_output=True, text=True).stdout
for i in range(struct.unpack('<I', rd(s+0x1010, 4))[0]):
    m = q(s+0x18+i*0x80); p = f3(m+0x10); print('symbol %d at %.1f %.1f %.1f, on %d' % (i, *p, rd(m+0x40, 1)[0]))
    aim = list(p); near = 99
    for turn in range(6):
        run('sh', 'tp.sh', str(n), *map(str, aim)); best = None; end = time.time()+.9
        while time.time() < end:
            x = f3(me+0x2260); d = sum((a-b)**2 for a, b in zip(x, p))**.5
            if best is None or d < best[0]: best = (d, x)
            time.sleep(.01)
        near = min(near, best[0]); taken = rd(s+i*0x80+0x86, 1) == b'\0'
        if taken: break
        aim = [u+(v-w)*.7 for u, v, w in zip(aim, p, best[1])]
    print('  nearest %.2f m, taken %s' % (near, rd(s+i*0x80+0x86, 1) == b'\0'))
    if rd(s+i*0x80+0x86, 1) == b'\0':
        for t in range(4): time.sleep(1.5); print(run('python', 'maxscarf.py'))
        break
