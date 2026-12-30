"""anims.py <seconds> [odd]: with "odd" only reports pieces where somebody walks on their own screen but slides with still legs on another; otherwise also which movements (Walk, Run, Idle...) every traveller really shows while they move, on every screen: average weight of each animation (table in DudeAnimationBarn = dude +0xa390: 64-byte entries from +0x298, weight +8, name +0x28). "legs" = share of the walking ones; the same traveller must look alike on all screens, legs near 0 while moving = gliding."""
import ctypes, re, struct, sys, time
k = ctypes.WinDLL('kernel32'); k.OpenProcess.restype = ctypes.c_void_p; k.ReadProcessMemory.argtypes = [ctypes.c_void_p]*3 + [ctypes.c_size_t, ctypes.c_void_p]
R = 'D:/DEV/JourneyTogether/runtime/'; C = {}
def rd(h, a, s): b = ctypes.create_string_buffer(s); k.ReadProcessMemory(h, a, b, s, None); return b.raw
for n in range(1, 5):
    t = open(R+'journey%d.log' % n, encoding='utf8', errors='replace').read(); h = k.OpenProcess(0x10, False, int(open(R+'pid%d' % n).read() or 0))
    if h: C[n] = (h, int(re.findall(r'game object ([0-9A-F]+)', t)[-1], 16), [int(x, 16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)', t)[-1]])
import math
D = {}; t0 = time.time(); LAST = {}
who = {1: {'me': 1, 'p': 2, '0': 2, '1': 3, '2': 4}, 2: {'me': 2, 'p': 1, '0': 1, '1': 3, '2': 4}, 3: {'me': 3, 'p': 4, '0': 1, '1': 2, '2': 4}, 4: {'me': 4, 'p': 3, '0': 1, '1': 2, '2': 3}}; TL = {}
while time.time()-t0 < float(sys.argv[1]):
    for n, (h, g, sh) in C.items():
        b = struct.unpack('<Q', rd(h, g+0x1e0, 8))[0]
        for name, d in [('me', b+0xb0), ('p', b+0x146f0)]+[(str(i), x) for i, x in enumerate(sh)]:
            if name != 'me' and not rd(h, (b if name == 'p' else d-0x146f0)+0xa2, 1)[0]: continue
            p = struct.unpack('<3f', rd(h, d+0x10, 12)); key = (who[n][name], n, name); now = time.time(); q = LAST.get(key)
            if q and now-q[1] < .08: continue
            LAST[key] = (p, now)
            if q:
                m = rd(h, d+0xa390+0x298, 196*64); L = {m[i*64+0x28:i*64+0x40].split(b'\0')[0].decode('latin1'): struct.unpack_from('<f', m, i*64+8)[0] for i in range(196)}
                TL.setdefault(key, []).append((now-t0, math.dist(p, q[0])/(now-q[1]), sum(w for a, w in L.items() if 0 < w < 2 and a.startswith(('Walk', 'Run', 'Jog'))), max(L, key=lambda a: L[a] if L[a] < 2 and not a.startswith('Add') else 0)))
            if not q or not .3 < math.dist(p, q[0])/(now-q[1]) < 30: continue
            r = D.setdefault(key, [0, 0, {}]); r[0] += 1; r[1] += math.dist(p, q[0])/(now-q[1]); m = rd(h, d+0xa390+0x298, 196*64)
            for i in range(196):
                w = struct.unpack_from('<f', m, i*64+8)[0]
                if .02 < w < 2:
                    a = m[i*64+0x28:i*64+0x40].split(b'\0')[0].decode('latin1'); r[2][a] = r[2].get(a, 0)+w
    time.sleep(.004)
glide = 0
for (t, n, name), v in sorted(TL.items()):
    own = [x for (q, m, nm), y in TL.items() if q == t and nm == 'me' for x in y]; run = []
    for x in v+[(1e9, 0, 1, '')]:
        o = [y for y in own if abs(y[0]-x[0]) < .2]; bad = name != 'me' and x[1] > .4 and x[1] < 12 and x[2] < .3 and o and min(y[2] for y in o) > .6
        if bad: run.append((x, o[0])); continue
        if len(run) > 3: glide += 1; print('GLIDES: traveller %d on screen %d (%s) from %.1f s for %.1f s, %.1f m/s, shows %s instead of %s' % (t, n, name, run[0][0][0], run[-1][0][0]-run[0][0][0], sum(r[0][1] for r in run)/len(run), run[len(run)//2][0][3], run[len(run)//2][1][3]))
        run = []
print('gliding pieces:', glide)
if 'odd' in sys.argv: sys.exit()
def legs_of(c, r): return sum(w for a, w in r.items() if a.startswith(('Walk', 'Run', 'Jog')))/c
short = 'odd' in sys.argv # only travellers who look different somewhere
odd = {t for t in range(1, 5) if (lambda L: L and max(L)-min(L) > .25)([legs_of(c, r) for (q, n, nm), (c, v, r) in D.items() if q == t and c > 5])}
if short: print('moved: %s, different legs: %s' % (sorted({k[0] for k in D}), sorted(odd) or 'nobody'))
for (t, n, name), (c, v, r) in sorted(D.items()):
    if short and (t not in odd or c < 6): continue
    legs = sum(w for a, w in r.items() if a.startswith(('Walk', 'Run', 'Jog')))/c
    print('traveller %d in copy %d (%-2s) %3d samples %4.1f m/s legs %.2f: %s' % (t, n, name, c, v/c, legs, ', '.join('%s %.2f' % (a, w/c) for a, w in sorted(r.items(), key=lambda x: -x[1])[:7])))
