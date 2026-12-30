"""varowner.py [copy]: which level element and creature each shared variable belongs to, and whether that creature is led by the guest of a pair (clientSimulate)."""
import sys,re,struct,bisect; from procmem import *
c0=int(sys.argv[1]) if len(sys.argv)>1 else 1; k=C(c0); g=int(re.findall(r'game object ([0-9A-F]+)',open(R+'journey%d.log'%c0,encoding='utf8',errors='replace').read())[-1],16)
vb=k.q(g+0x260); tb=k.q(g+0x258); n=struct.unpack('<I',k.rd(vb+0x2008,4))[0]; ne=struct.unpack('<I',k.rd(tb+0x4008,4))[0]; P=[]
for i in range(ne):
    e=k.q(tb+8+i*8)
    if not e: continue
    P.append((e,e,0)); d=k.rd(e+0x48,0x100) or b''
    P+=[(struct.unpack_from('<Q',d,o)[0],e,0x48+o) for o in range(0,len(d)-7,8)]
P.sort(); K=[p[0] for p in P]
for i in range(n):
    v=k.q(vb+8+i*32); p,e,o=P[bisect.bisect_right(K,v)-1]; l=k.q(e+0x48); cnt=(k.q(l+0x10) if l else 0) or 0; own=[]
    if 0<cnt<64: own=[k.rd(x+0x1258,1)[0] for x in (k.q(k.q(l+8)+j*8) for j in range(cnt)) if x and k.q(x)&0xffffff==0x5ce668]
    print(i,'variable',hex(k.q(v)&0xffffff),'at +%x of'%(v-p),'element' if not o else 'field %x of element'%o,hex(k.q(e)&0xffffff),'creatures',cnt,'guest-led',own)
