"""dis.py <start> <length> [...]: disassemble the test exe with names of strings and callers; 'x<addr>' lists callers of a function."""
import pefile, capstone, re, struct, sys, bisect
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); p.parse_data_directories([3]); d = p.get_memory_mapped_image()
fn = sorted((e.struct.BeginAddress, e.struct.EndAddress) for e in p.DIRECTORY_ENTRY_EXCEPTION); st = [a for a, _ in fn]
md = capstone.Cs(capstone.CS_ARCH_X86, capstone.CS_MODE_64); a = sys.argv[1:]
while a:
    if a[0][0] == 'x':
        t = int(a.pop(0)[1:], 16); print('--- callers of', hex(t))
        for m in re.finditer(rb'[\xe8\xe9]', d[0x1000:0x49c000]):
            o = m.start()+0x1000
            if o+5+struct.unpack_from('<i', d, o+1)[0] == t: print('  ', hex(o), 'in', hex(fn[bisect.bisect_right(st, o)-1][0]))
        for m in re.finditer(re.escape(struct.pack('<Q', 0x140000000+t)), d): print('   pointer at', hex(m.start()))
        continue
    s, n = int(a.pop(0), 16), int(a.pop(0), 16); print('---', hex(s))
    for i in md.disasm(d[s:s+n], s):
        o = i.op_str; m = re.search(r'rip ([+-]) (0x[0-9a-f]+)', o)
        if m:
            t = i.address+i.size+(1 if m[1] == '+' else -1)*int(m[2], 16); z = d[t:t+60].split(b'\0')[0]; o += ' ; '+hex(t)
            if len(z) > 3 and all(31 < c < 127 for c in z): o += ' "'+z.decode()+'"'
            elif 'xmm' in o and 'dword' in o: o += ' %g' % struct.unpack_from('<f', d, t)[0]
        print(hex(i.address), i.mnemonic, o)
