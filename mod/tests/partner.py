"""partner.py: every function of the test exe that reads the built-in partner (barn+0x146F0.., shown flags +0xa2/+0xa4, host +8), with the element it belongs to, its place in the class table and callers."""
import pefile, capstone, struct, re, bisect, collections, pickle, os
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); p.parse_data_directories([3]); d = p.get_memory_mapped_image()
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64)
CACHE = '../../runtime/partner.pkl'  # a full pass over the exe is slow: kept until the exe or this file changes
if os.path.exists(CACHE) and os.path.getmtime(CACHE) > max(os.path.getmtime(__file__), os.path.getmtime('../../test/Journey.exe.unpacked.exe')):
    pieces, hits, calls, ptr, tag = pickle.load(open(CACHE, 'rb'))
else:
    fr = sorted((e.struct.BeginAddress, e.struct.EndAddress, e.struct.UnwindData) for e in p.DIRECTORY_ENTRY_EXCEPTION)
    def root(b, u):  # chained pieces belong to the first piece
        while (d[u] >> 3) & 4:
            n = d[u+2]; o = u+4+((n+1)&~1)*2; b, _, u = struct.unpack_from('<III', d, o)
        return b
    R = [(b, e, root(b, u)) for b, e, u in fr]; pieces = collections.defaultdict(list)
    for b, e, r in R: pieces[r].append((b, e))
    st = [b for b, _, _ in R]
    def owner(a): i = bisect.bisect_right(st, a)-1; return R[i][2] if i >= 0 and R[i][0] <= a < R[i][1] else None
    hits = collections.defaultdict(list); calls = collections.defaultdict(set)
    hit = re.compile(r'\[(r\w+)(?: \+ r\w+(?:\*\d)?)? \+ (0x[0-9a-f]+)\]'); imm = re.compile(r', (0x[0-9a-f]+)$')
    for r, ps in pieces.items():
        if not 0x9000 < r < 0x2a0000: continue
        barn = set(); game = False
        for b, e in sorted(ps):
            for i in md.disasm(d[b:e], b):
                o = i.op_str; m = hit.search(o)
                if i.mnemonic in ('call', 'jmp') and o.startswith('0x'):
                    t = int(o, 16)
                    if i.mnemonic == 'call' or owner(t) != r: calls[t].add((i.address, r))
                if m:
                    v = int(m[2], 16)
                    if 0x146f0 <= v < 0x28dd0: hits[r].append((i.address, 'P', i.mnemonic+' '+o))
                    elif v in (0xa2, 0xa4) and 'byte ptr' in o and m[1] not in ('rsp', 'rbp'): hits[r].append((i.address, 'S', i.mnemonic+' '+o))
                m = imm.search(o)
                if m and 0x146f0 <= int(m[1], 16) < 0x14800: hits[r].append((i.address, 'P', i.mnemonic+' '+o))
    ptr = collections.defaultdict(list)
    for i in range(0x49c000, 0x700000, 8):
        v = struct.unpack_from('<Q', d, i)[0]-0x140000000
        if 0x1000 < v < 0x49c000: ptr[v].append(i)
    tag = {f: [x for x in h] for f, h in hits.items() if any(k == 'P' for _, k, _ in h) or sum(1 for x in h) >= 1 and any('0x1e0]' in 'x' or True for x in h)}
    pickle.dump((dict(pieces), dict(hits), dict(calls), dict(ptr), tag), open(CACHE, 'wb'))
src = open('../src/multi.cpp', encoding='utf8').read(); hk = {int(x, 16) for x in re.findall(r'0x([0-9a-f]{5,6})\b', src)}
if __name__ == '__main__':
    for f in sorted(tag):
        h = tag[f]; k = ''.join(sorted({x[1] for x in h}))
        print('%x %-2s n=%-3d %-7s vt=%s callers=%s' % (f, k, len(h), 'HOOKED' if any(b <= a < e for a in hk for b, e in pieces[f]) else '', ','.join('%x' % x for x in ptr.get(f, [])[:3]), ','.join('%x' % c for c in sorted({c for _, c in calls.get(f, ())})[:5])))
