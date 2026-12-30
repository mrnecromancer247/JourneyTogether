"""elem.py <copy> <level> <element>...: live bytes of level elements, with their class (vtable) and update function; --save F / --diff F to compare."""
import ctypes, gzip, re, struct, subprocess, sys, time, pickle
a = sys.argv[1:]; f = d = None
if '--save' in a: i = a.index('--save'); f = a[i+1]; del a[i:i+2]
if '--diff' in a: i = a.index('--diff'); d = pickle.load(open(a[i+1], 'rb')); del a[i:i+2]
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; c = a[0]; L = R+'journey%s.log' % c; h = k.OpenProcess(0x10, False, int(open(R+'pid'+c).read()))
def rd(x, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, x, b, s, None); return b.raw
b = gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz' % a[1], 'rb').read()).decode('latin1')
N = {m[2].split('|')[-1]: m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b)}
t = lambda: open(L, encoding='utf8', errors='replace').read()
n = len(t()); subprocess.run(['sh', 'lua.sh', c, '@ptr '+' '.join(N[x] for x in a[2:])]); time.sleep(.6)
P = dict(re.findall(r'\[ptr\] (\w+) (\w+)', t()[n:])); out = {}
for x in a[2:]:
    p = int(P.get(N[x], '0'), 16); z = rd(p, 0x120); v = struct.unpack('<Q', z[:8])[0]; u = struct.unpack('<Q', rd(v+0x10, 8))[0]; out[x] = z
    print('%-28s at %x class %x update %x' % (x, p, v & 0xffffff, u & 0xffffff), end=' ')
    if d: print(' '.join('+%x:%s>%s' % (i, d[x][i:i+4].hex(), z[i:i+4].hex()) for i in range(0, 0x120, 4) if d[x][i:i+4] != z[i:i+4]))
    else: print(z[:0x60].hex())
if f: pickle.dump(out, open(f, 'wb'))
