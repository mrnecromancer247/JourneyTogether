"""carpets.py <level> <seconds> <creature>...: place, owner (host or partner) and state of creatures in every running test copy, twice a second."""
import ctypes, gzip, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; b = gzip.decompress(open('../../test/Data/Scripts/Level_%s/__DynamicNodeInstances.lua.gz' % sys.argv[1], 'rb').read()).decode('latin1')
N = {m[2].split('|')[-1]: m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b)}; names = sys.argv[3:]; C = {}
def rd(h, a, s): x = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, x, s, None); return x.raw
for n in range(1, 5): subprocess.run(['sh', 'lua.sh', str(n), '@ptr '+' '.join(N[c] for c in names)])
time.sleep(1)
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read()))
    C[n] = (h, struct.unpack('<Q', rd(h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x1e0, 8))[0], {c: int(re.findall(r'\[ptr\] %s (\w+)' % N[c], t)[-1], 16) for c in names})
end = time.time()+float(sys.argv[2])
while 1:
    for n, (h, barn, m) in C.items():
        out = []
        for c, a in m.items():
            o = rd(h, a, 0x1260); out.append('%s [%s] %s owner %s' % (c, ' '.join('%.1f' % x for x in struct.unpack_from('<3f', o, 0x110)), 'on' if o[9] else 'off', 'partner' if o[0x1258] else 'host'))
        me = struct.unpack('<3f', rd(h, barn+0xc0, 12)); print('copy %d (%s) at %.0f %.0f %.0f: %s' % (n, 'host' if rd(h, barn+8, 1)[0] else 'partner', *me, ' | '.join(out)))
    print()
    if time.time() > end: break
    time.sleep(.5)
