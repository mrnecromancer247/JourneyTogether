"""strref.py <text> [...]: places of strings that begin with a text, and the functions that refer to them."""
import pefile, struct, bisect, sys, re, numpy as np
p = pefile.PE('../../test/Journey.exe.unpacked.exe', fast_load=True); p.parse_data_directories([3]); d = p.get_memory_mapped_image()
st = sorted(e.struct.BeginAddress for e in p.DIRECTORY_ENTRY_EXCEPTION)
t = np.frombuffer(d[0x1000:0x49c000], np.uint8); a = np.arange(len(t)-4)+0x1000
v = t[:-4].astype(np.int64) | t[1:-3].astype(np.int64) << 8 | t[2:-2].astype(np.int64) << 16 | t[3:-1].astype(np.int64) << 24
v = np.where(v > 2**31, v-2**32, v)+a+4
for s in sys.argv[1:]:
    for m in re.finditer(rb'(?<=\0)'+re.escape(s.encode()), d):
        o = m.start(); print(hex(o), d[o:o+60].split(b'\0')[0], 'code', [(hex(int(x)), hex(st[bisect.bisect_right(st, int(x))-1])) for x in a[v == o]],
            'data', [hex(x.start()) for x in re.finditer(re.escape(struct.pack('<Q', 0x140000000+o)), d)])
