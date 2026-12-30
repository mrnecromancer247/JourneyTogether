"""where.py <level> <trigger type or name>...: level elements with their settings and the places (markers, regions, meshes) they name."""
import gzip, re, struct, sys, glob
D = '../../test/Data/Scripts/Level_%s/' % sys.argv[1]
T = {f.replace('\\', '/').split('/')[-1]: gzip.decompress(open(f, 'rb').read()).decode('latin1').replace('\r', '') for f in glob.glob(D+'*.gz')}
O = {}
for f, b in T.items():
    for m in re.finditer(r'\{ ObjectName = "(\w+)"(.*?)(?=\n, \{ ObjectName|\Z)', b, re.S): O[m[1]] = (f, m[2])
B = {f: open(D+f, 'rb').read() for f in ('HullInstances.lua.bin', 'DecorationMeshInstances.lua.bin')}
def place(h, deep=0):
    if h in O:
        f, v = O[h]; n = re.search(r'GardenerName = "([^"]*)"', v); n = n[1].split('|')[-1] if n else '?'
        p = re.search(r'Position = \{([^}]*)\}', v)
        if p: return ['%s %s @ %s' % (f[2:9], n, p[1])]
        if 'Clump' in f and deep < 2: return [x for y in re.findall(r'"([0-9a-f]{32})"', v)[:12] for x in place(y, deep+1)]
        t = re.search(r'Type = "(\w+)"', v); return ['-> %s %s' % (t[1] if t else f, n)]
    for f, d in B.items():
        i = d.find(h.encode())
        if i > 0:
            c = [struct.unpack_from('<3f', d, i-o) for o in range(16, 129, 4)]; c = [(o, p) for o, p in zip(range(16, 129, 4), c) if all(1 < abs(x) < 3000 for x in p)]
            return ['%s %s @ %s' % (f[:4], d[i+0x40:i+0x5c].split(b'\0')[0].decode('latin1'), ['%d: %.1f %.1f %.1f' % (o, *p) for o, p in c[-3:]])]
    return ['?'+h]
for h, (f, v) in O.items():
    t = re.search(r'Type = "(\w+)"', v); n = re.search(r'GardenerName = "([^"]*)"', v)
    if not any((t and a == t[1]) or (n and a == n[1].split('|')[-1]) for a in sys.argv[2:]): continue
    print('##', t[1] if t else f, n and n[1].split('|')[-1], re.sub(r'\s+', ' ', re.sub(r'Names\["\w+"\]', 'N', v[v.find('Vars'):]))[:420])
    for k, x in re.findall(r'(\w+) = Names\["(\w+)"\]', v): print('    ', k, *place(x)[:6], sep=' | ')
