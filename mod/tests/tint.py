"""Per copy and character: cloth pieces (index, element, drawn state, place) and which material fields differ from the own robe."""
import sys; sys.argv=[sys.argv[0],'0.05']
exec(open('check4.py').read().split("if '-o' in sys.argv")[0])
Q=lambda c,a:struct.unpack('<Q',rd(c,a,8))[0]; I=lambda c,a:struct.unpack('<I',rd(c,a,4))[0]
def pieces(c,d):
    g=Q(c,d+0x9b40); n=min(I(c,g+0x91b0),8) if g else 0; r=[]
    for j in range(n):
        q=Q(c,g+j*32); q=Q(c,q+0x10) if q else 0; q=Q(c,q+0x18) if q else 0
        if q: r.append(q)
    return r
for c,(b,v) in zip(cs,views):
    at=Q(c,c.game+0x108); print('== copy',c.n,{w:h for w,(h,_) in v.items()}); base=None
    for nm,d in [('me',b+0xb0),('game',b+0x146f0)]+[('slot%d'%i,x) for i,x in enumerate(c.d)]:
        P=pieces(c,d); print('  %-6s body %s'%(nm,['%.1f'%x for x in F(rd(c,d+0x10,12))]),'pieces',len(P))
        for j,q in enumerate(P):
            i=(q-at-0x80)//0xd00; raw=rd(c,q,0xd00); rec=rd(c,at+0x270080+i*0xe0,0xe0)
            print('     #%d idx %d el %d state %d tint %s place %s'%(j,i,struct.unpack_from('<I',raw,0xc94)[0],struct.unpack_from('<I',rec,0x98)[0],['%.2f'%x for x in F(raw,0xca8)],['%.1f'%x for x in F(rec,0)]))
            if nm=='me': base=(base or [])+[raw]
            elif base and j<len(base):
                df=[k for k in range(0xc00,0xd00,4) if raw[k:k+4]!=base[j][k:k+4]]
                print('        differs:',' '.join('%x:%.3g/%.3g'%(k,F(raw,k,1)[0],F(base[j],k,1)[0]) for k in df)[:420])
