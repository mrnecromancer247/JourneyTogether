"""cloths.py <copy> <x> <y> <z>: put one test copy on several spots round a glowing cloth; print how brightly each cloth lights up in every copy.
The marks live in the level element ProtoClothGlow (class table 0x663fe8): +0x48 cloth list, +0x58 marks of 0x20 bytes (glow, touched)."""
import ctypes, re, struct, subprocess, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; me = int(sys.argv[1]); X, Y, Z = map(float, sys.argv[2:5])
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
q = lambda h, a: struct.unpack('<Q', rd(h, a, 8))[0]
M = {}; T0 = time.time()
for n in range(1, 5):
    try: h = k.OpenProcess(0x410, False, int(open(R+'pid%d' % n).read()))
    except OSError: continue
    if not h: continue
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); g = int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16)
    found = {int(x, 16) for x in re.findall(r'glowing cloth element ([0-9A-F]+)', t)}
    good = []
    for o in found:
        l = q(h, o+0x48); c = q(h, l+0x10) if l else 0; p = q(h, o+0x58)
        if 0 < c < 200 and p: good.append((p, c))
    M[n] = (h, good); print('copy %d: %d elements, %s cloths' % (n, len(good), [c for _, c in good]))
print('search %.0f s' % (time.time()-T0))
best = {n: {} for n in M}
for dx, dy, dz in [(dx, dy, dz) for dy in (0, 3, 6) for dx, dz in ((0, 0), (2, 0), (-2, 0), (0, 2), (0, -2))]:
    subprocess.run(['sh', 'lua.sh', str(me), 'local d=game:playerBarn():GetLocalDude() d:DebugTeleport({%f,%f,%f,1},game:cameraSystem())' % (X+dx, Y+dy, Z+dz)])
    end = time.time()+1.2
    while time.time() < end:
        for n, (h, good) in M.items():
            for e, (p, c) in enumerate(good):
                b = rd(h, p, c*0x20)
                for i in range(c):
                    v, on = struct.unpack_from('<fB', b, i*0x20); o = best[n].get((e, i), (0, 0)); best[n][e, i] = (max(o[0], v), max(o[1], on))
        time.sleep(.03)
for n in best: print('copy %d lit:' % n, {k: '%.2f%s' % (v, ' touched' if on else '') for k, (v, on) in best[n].items() if v > .02 or on} or 'none')
