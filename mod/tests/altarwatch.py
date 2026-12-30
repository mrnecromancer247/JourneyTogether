"""altarwatch.py <level> <zone> [seconds]: wait until the altar's zone is switched on in all four copies (byte +8), only by reading memory; says when each one did."""
import ctypes, re, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
def rd(h, x, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, x, b, s, None); return b.raw
W = {}
for c in '1234':
    o = subprocess.run([sys.executable, 'elem.py', c, sys.argv[1], sys.argv[2]], capture_output=True, text=True).stdout
    W[c] = k.OpenProcess(0x10, False, int(open('D:/DEV/JourneyTogether/runtime/pid'+c).read())), int(re.search(r' at (\w+)', o)[1], 16)
print('watching', {c: hex(a) for c, (h, a) in W.items()}, flush=True); on = set(); end = time.time()+(float(sys.argv[3]) if len(sys.argv) > 3 else 600)
while len(on) < 4 and time.time() < end:
    for c, (h, a) in W.items():
        if c not in on and rd(h, a+8, 1) == b'\1': on.add(c); print('copy', c, 'altar on', flush=True)
    time.sleep(.2)
print('ALL ON' if len(on) == 4 else 'on only in %s' % sorted(on))
