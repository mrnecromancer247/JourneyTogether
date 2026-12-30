"""menupeek.py: state of the game's menu module in every running test copy (+0x20 pause open, +0x21 journey begun, +0x3c.. requests)."""
import ctypes, struct
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
for n in '1234':
    try: h = k.OpenProcess(0x10, False, int(open('../../runtime/pid'+n).read()))
    except OSError: continue
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    print(n, 'visible,?,?,begun', rd(0x143772ab0, 4).hex(' '), '| menu state', struct.unpack('<i', rd(0x14376ae90, 4))[0], '| action', struct.unpack('<i', rd(0x143772ad8, 4))[0])
