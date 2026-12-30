"""water.py <seconds> [step]: height of the water in the temple (Ruins, Marker219_G1), of each traveller and whether the game pair is linked, in every running test copy."""
import ctypes, gzip, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
b = gzip.decompress(open('../../test/Data/Scripts/Level_Ruins/__TriggerInstances.lua.gz', 'rb').read()).decode('latin1')
ID = [m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b) if m[2].split('|')[-1] == 'AntiGravityZone1_G1'][0]
def rd(h, a, s): x = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, x, s, None); return x.raw
q = lambda h, a: struct.unpack('<Q', rd(h, a, 8))[0]; f = lambda h, a: struct.unpack('<f', rd(h, a, 4))[0]
for n in range(1, 5): subprocess.run(['sh', 'lua.sh', str(n), '@ptr '+ID])
time.sleep(1)
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); m = re.findall(r'\[ptr\] %s (\w+)' % ID, t); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0))
    if h and m: C[n] = (h, int(m[-1], 16), int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16))
t0 = time.time()
while time.time()-t0 < float(sys.argv[1]):
    r = []
    for n, (h, z, g) in C.items(): bn = q(h, g+0x1e0); r.append('%d: water %.1f me %.1f%s' % (n, f(h, q(h, z+0x48)+0x14), f(h, bn+0xc4), '' if rd(h, bn+0xa2, 1)[0] else ' no pair'))
    print('%2.0fs ' % (time.time()-t0)+' | '.join(r)); time.sleep(float(sys.argv[2]) if len(sys.argv) > 2 else 2)
