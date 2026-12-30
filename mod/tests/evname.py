"""evname.py <level> <number>...: names of the shared level events that the log calls "event N", asked from running test copy 1."""
import ctypes, gzip, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; b = gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz' % sys.argv[1], 'rb').read()).decode('latin1')
h = k.OpenProcess(0x10, False, int(open(R+'pid1').read())); t = open(R+'journey1.log', encoding='utf8', errors='replace').read()
def rd(a, s): x = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, x, s, None); return x.raw
q = lambda a: struct.unpack('<Q', rd(a, 8))[0]; tb = q(int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x258); want = {q(tb+8+int(i)*8): i for i in sys.argv[2:]}
N = {m[1]: m[2].split('|')[-1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"', b)}; ids = list(N); n0 = len(t)
for i in range(0, len(ids), 100): subprocess.run(['sh', 'lua.sh', '1', '@ptr '+' '.join(ids[i:i+100])]); time.sleep(.25)
time.sleep(.5)
for m in re.finditer(r'\[ptr\] (\w+) (\w+)', open(R+'journey1.log', encoding='utf8', errors='replace').read()[n0-200:]):
    if int(m[2], 16) in want: print(want.pop(int(m[2], 16)), N.get(m[1]))
