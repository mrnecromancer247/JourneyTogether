"""twoonly.py: level elements whose code knows the partner directly, by name, with "handled" when multi.cpp mentions an address inside the function, and the levels that use them."""
import pefile, struct, re, gzip, glob, os, collections
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); d = p.get_memory_mapped_image(); c = d[:0x260000]
use = collections.defaultdict(dict)
for f in glob.glob('../../test/Data/Scripts/Level_*/__TriggerInstances.lua.gz'):
    lv = os.path.basename(os.path.dirname(f))[6:]
    if lv in ('Bryan', 'Chris', 'Matt', 'Graveyard'): continue
    for t in re.findall(r'GardenerName = "[^"]*"\s*, Type = "(\w+)"', gzip.decompress(open(f, 'rb').read()).decode('latin1')): use[t][lv] = use[t].get(lv, 0)+1
src = open('../src/multi.cpp', encoding='utf8').read(); hooked = {int(x, 16) for x in re.findall(r'0x(1[4-9a-f][0-9a-f]{4}|2[0-9a-f]{5})\b', src)}
starts = [0x155000+m.end() for m in re.finditer(rb'\xcc+(?=[^\xcc])', c[0x155000:]) if (0x155000+m.end()) % 16 == 0]; ref = {}
for i in range(0x5c0000, 0x690000, 8):
    v = struct.unpack_from('<Q', d, i)[0]-0x140000000
    if 0x155000 < v < 0x260000: ref.setdefault(v, i)
names = {}
for t in use:
    for m in re.finditer(b'\0'+t.encode()+b'\0', d[0x5c0000:0x690000]): names[0x5c0000+m.start()+1] = t
keys = sorted(names)
for a, b in zip(starts, starts[1:]+[0x260000]):
    body = c[a:b]
    if not (b'\xf0\x46\x01\x00' in body or b'\x00\x47\x01\x00' in body or b'\xa2\x00\x00\x00' in body and b'\xe0\x01\x00\x00' in body): continue
    r = ref.get(a); n = max((k for k in keys if r and k < r and r-k < 0x200), default=None); t = names.get(n, '?')
    print('%x %-8s %-26s %s' % (a, 'handled' if any(a <= h < b for h in hooked) else '', t, ' '.join('%s:%d' % x for x in sorted(use[t].items())) if t != '?' else ''))
