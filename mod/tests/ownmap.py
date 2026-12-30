"""ownmap.py: which element classes ask "is this creature moved by another copy?" (0x9b5e0): function, its place in class tables, functions calling it."""
import pefile,struct,re,bisect
p=pefile.PE('../../test/Journey.exe.unpacked.exe',fast_load=True); p.parse_data_directories([3]); d=p.get_memory_mapped_image()
fn=sorted(e.struct.BeginAddress for e in p.DIRECTORY_ENTRY_EXCEPTION)
tab={}
for a in range(0x553000,min(len(d)-8,0x6c0000),8):
    v=struct.unpack_from('<Q',d,a)[0]-0x140000000
    if 0x1000<v<0x49c000: tab.setdefault(v,[]).append(a)
calls={}
for m in re.finditer(rb'[\xe8\xe9]',d[0x1000:0x49c000]):
    o=m.start()+0x1000; calls.setdefault(o+5+struct.unpack_from('<i',d,o+1)[0],[]).append(o)
def start(o): # walk back over split functions to one that is called or listed
    i=bisect.bisect_right(fn,o)-1
    while i>0 and fn[i] not in tab and fn[i] not in calls: i-=1
    return fn[i]
def up(f,n=0):
    for t in tab.get(f,[]): print('  '*n+' table',hex(t))
    for c in calls.get(f,[])[:6]:
        g=start(c); print('  '*n+' <- %s in %s'%(hex(c),hex(g))); 
        if n<2 and g not in tab: up(g,n+1)
        elif g in tab: print('  '*n+'    tables',[hex(x) for x in tab[g][:4]])
for c in calls[0x9b5e0]: f=start(c); print(hex(c),'in',hex(f)); up(f)
