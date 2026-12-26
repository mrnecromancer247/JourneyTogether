"""Whose robe is each drawn cloth piece, per copy: owner, hidden flag, cloth state/texture element, position of body and cloth."""
import sys; sys.argv=[sys.argv[0],'0.05']
exec(open('check4.py').read().split("if '-o' in sys.argv")[0])
I=lambda c,a:struct.unpack('<i',rd(c,a,4))[0]; Q=lambda c,a:struct.unpack('<Q',rd(c,a,8))[0]
for c,(b,v) in zip(cs,views):
    at=Q(c,c.game+0x108); print('== copy',c.n, {w:h for w,(h,_) in v.items()})
    for nm,d in [('me',b+0xb0),('game',b+0x146f0)]+[('slot%d'%i,x) for i,x in enumerate(c.d)]:
        out=[]
        for o in (0x210,):
            p=Q(c,d+o); p=Q(c,p+0x10) if p else 0; p=Q(c,p+0x18) if p else 0
            i=(p-at-0x80)//0xd00 if p else -1
            if 0<=i<0x300: out.append((i,'el',I(c,at+0xd14+i*0xd00),'state',I(c,at+0x2700d4+i*0xe0+0x44),'cloth',['%.1f'%x for x in F(rd(c,at+0x270080+i*0xe0,12))],'hdr',rd(c,p,0x20).hex()))
        print('  %-6s body'%nm,['%.1f'%x for x in F(rd(c,d+0x10,12))],'hidden',rd(c,d+0x201c,1).hex(),'ready',rd(c,d+0x1479,1).hex(),out)
