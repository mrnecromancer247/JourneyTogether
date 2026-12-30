"""menuscan.py save <copy> <file> | diff <a> <b> [<c>]: snapshot of the exe's small static data; diff lists bytes that are x in a, y in b (and x again in c)."""
import ctypes, sys, numpy as np
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
BASE, A, Z = 0x140000000, 0x729000, 0x89dd000
if sys.argv[1] == 'save':
    h = k.OpenProcess(0x10, False, int(open('../../runtime/pid'+sys.argv[2]).read())); n = Z-A; b = ctypes.create_string_buffer(n); got = ctypes.c_size_t()
    print(k.ReadProcessMemory(h, BASE+A, b, n, ctypes.byref(got)), hex(got.value)); open(sys.argv[3], 'wb').write(b.raw)
else:
    f = [np.fromfile(x, np.uint8) for x in sys.argv[2:]]; m = (f[0] != f[1]) & (f[0] < 16) & (f[1] < 16)
    for i, x in enumerate(f[2:]): m &= x == f[i % 2]
    at = np.nonzero(m)[0]; print(len(at)); [print(hex(i+A), [int(x[i]) for x in f]) for i in at[:150]]
