"""Reads matchmaking flags from running test copies."""
import ctypes, re, struct, subprocess
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p
k.ReadProcessMemory.argtypes = [ctypes.c_void_p, ctypes.c_void_p, ctypes.c_void_p, ctypes.c_size_t, ctypes.c_void_p]
import sys
pids = dict((int(a.split(':')[0]),int(a.split(':')[1])) for a in sys.argv[1:])  # copy:pid
for n, pid in pids.items():
    g = int(re.findall(r'game object ([0-9A-F]+)', open(f'D:/DEV/JourneyTogether/runtime/journey{n}.log', errors='replace').read())[-1], 16)
    h = k.OpenProcess(0x10, False, pid)
    def rd(a, s):
        b = ctypes.create_string_buffer(s); return b.raw if k.ReadProcessMemory(h, a, b, s, None) else None
    m = struct.unpack('<Q', rd(g + 0x180, 8))[0]
    print(f'copy {n}: state {struct.unpack("<I", rd(m+0x2c,4))[0]} searching/inroom {rd(m+0x41f,2).hex()} enabled {rd(m+0x421,2).hex()} sent {rd(m+0x5f0,1).hex()} active/free {rd(m+0x11db4,2).hex()}')
    print('  mine', [round(v,1) for v in struct.unpack('<3f', rd(m+0x5d0, 12))], struct.unpack('<IIIHBB', rd(m+0x5e0, 16)), 'myId', hex(struct.unpack('<Q', rd(m+0x30,8))[0]))
    for i in range(4):
        r = rd(m+0x430+i*0x60, 0x60); print('  slot', i, [round(v,1) for v in struct.unpack('<3f', r[:12])], struct.unpack('<IIIHBB', r[16:32]), 'id', hex(struct.unpack('<Q', r[32:40])[0]), 'name', r[40:72].split(b'\0')[0], 'flags48..', r[0x48:0x58].hex())
