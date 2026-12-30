"""pairing.py: share of the last second in which the level allowed the game to form a new pair (matchmaker +0x421), for every running test copy. 0% = the level forbids it here (SuppressAutoLobby)."""
import ctypes, re, struct, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'
for n in range(1, 5):
    h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0)); t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read()
    if not h: continue
    def rd(a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
    q = lambda a: struct.unpack('<Q', rd(a, 8))[0]; m = q(int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)+0x180); e = time.time()+1; v = []
    while time.time() < e: v.append(rd(m+0x421, 1)[0]); time.sleep(.001)
    print('copy %d: new pairs allowed %d%%' % (n, 100*sum(map(bool, v))/len(v)))
