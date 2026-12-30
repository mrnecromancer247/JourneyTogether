"""regcheck.py: the game's compiler knows which registers a small function leaves alone and keeps values in them across the call; a C++ hook destroys them.
Looks behind every hooked direct call (Redirect sites, all callers of Replace targets) for a volatile register that is read before it is written."""
import pefile, capstone, re, struct, bisect
from capstone import x86
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); d = p.get_memory_mapped_image(); md = capstone.Cs(3, 8); md.detail = True
src = open('../src/multi.cpp', encoding='utf8').read(); kept = set(re.findall(r'Keeping\(\(void\*\)(\w+)', src))
sites = {int(a, 16): (int(b, 16), h) for a, b, h in re.findall(r'Redirect\(0x(\w+),0x(\w+),\(void\*\)(\w+)', src)}
for t, h in re.findall(r'Replace\(0x(\w+),\w+,[^,]+,(?:Keeping\()?\(void\*\)(\w+)', src):
    t = int(t, 16)
    for m in re.finditer(rb'[\xe8\xe9]', d[0x1000:0x49c000]):
        o = m.start()+0x1000
        if o+5+struct.unpack_from('<i', d, o+1)[0] == t: sites[o] = (t, h)
V = {'rcx','rdx','r8','r9','r10','r11','xmm1','xmm2','xmm3','xmm4','xmm5'}
def full(r):
    m = re.fullmatch(r'(r\d+)[dwb]?', r)
    if m: return m[1]
    return {'ecx':'rcx','cx':'rcx','cl':'rcx','ch':'rcx','edx':'rdx','dx':'rdx','dl':'rdx','dh':'rdx'}.get(r, r)
def walk(a, live, depth, seen):
    out = []
    while depth > 0 and live and (a, frozenset(live)) not in seen:
        seen.add((a, frozenset(live))); i = next(md.disasm(bytes(d[a:a+16]), a), None)
        if not i: break
        depth -= 1; r, w = i.regs_access(); r = {full(i.reg_name(x)) for x in r}; w = {full(i.reg_name(x)) for x in w}
        zero = i.mnemonic in ('xor','xorps','pxor','sub') and len(i.operands) == 2 and i.op_str.split(', ')[0] == i.op_str.split(', ')[1]
        if i.mnemonic == 'call' or i.mnemonic == 'ret' or i.mnemonic == 'int3': break
        if not zero:
            for x in (r & live): out.append((hex(i.address), x, i.mnemonic+' '+i.op_str))
            live = live-r
        live = live-w
        if i.mnemonic == 'jmp':
            if i.operands[0].type != x86.X86_OP_IMM: break
            a = i.operands[0].imm; continue
        if i.mnemonic.startswith('j'): out += walk(i.operands[0].imm, set(live), depth, seen)
        a = i.address+i.size
    return out
for s, (t, h) in sorted(sites.items()):
    bad = [] if d[s] == 0xe9 else walk(s+5, set(V), 60, set())
    print(hex(s), '->', hex(t), h, 'JUMP (tail call)' if d[s] == 0xe9 else ('ok' if not bad else ('kept: ' if h in kept else 'NEEDS ')+'; '.join(map(str, bad))))
