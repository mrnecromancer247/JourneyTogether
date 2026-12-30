"""xref.py <addr> [...]: instructions that refer to these addresses of the test exe, with their functions."""
import pefile, struct, bisect, sys
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); p.parse_data_directories([3]); d = p.get_memory_mapped_image()
fn = sorted((e.struct.BeginAddress, e.struct.EndAddress) for e in p.DIRECTORY_ENTRY_EXCEPTION); st = [a for a, _ in fn]
want = {int(a, 16) for a in sys.argv[1:]}; t = d[0x1000:0x49c000]
import numpy as np
for k in range(4):
    v = np.frombuffer(t[k:k+(len(t)-k)//4*4], dtype='<i4').astype(np.int64); at = np.arange(len(v))*4+k+0x1000
    for x in want:
        for extra in (0, 1, 4):
            for o in at[(v+at+4+extra) == x]: print(hex(x), 'at', hex(o), 'in', hex(fn[bisect.bisect_right(st, o)-1][0]), '' if not extra else '+imm%d' % extra)
