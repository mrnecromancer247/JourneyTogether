"""wind.py <level> <seconds> <WindBattle name>: strength of the storm (0..1) in every running test copy, 5 times a second: samples, largest difference, and a line of values per copy."""
import ctypes, gzip, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; b = gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz' % sys.argv[1], 'rb').read()).decode('latin1')
ID = [m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b) if m[2].split('|')[-1] == sys.argv[3]][0]; C = {}
def rd(h, a, s): x = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, x, s, None); return x.raw
for n in range(1, 5): subprocess.run(['sh', 'lua.sh', str(n), '@ptr '+ID])
time.sleep(1)
for n in range(1, 5):
    h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0)); m = re.findall(r'\[ptr\] %s (\w+)' % ID, open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read())
    if h and m: C[n] = (h, int(m[-1], 16), [], [])
end = time.time()+float(sys.argv[2])
while time.time() < end:
    for h, a, v, s in C.values(): v.append(struct.unpack('<f', rd(h, a+0x3a8, 4))[0]); s.append((rd(h, a+8, 1)[0], rd(h, a+0x3ac, 1)[0]))
    time.sleep(.2)
D = [max(x)-min(x) for x in zip(*(c[2] for c in C.values()))]
print('samples %d, difference between copies: worst %.2f, mean %.3f' % (len(D), max(D), sum(D)/len(D)))
for n, c in C.items(): print('copy %d on %d: %s' % (n, c[3][-1][0], ' '.join('%.2f' % x for x in c[2][::max(1, len(D)//24)])))
