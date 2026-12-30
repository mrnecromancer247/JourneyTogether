"""How full the cloth draw buffers are, per copy: elements 2/3 = own robe/scarf, 4/5 = others' robes/scarves."""
import sys; sys.argv=[sys.argv[0],'0.05']
exec(open('check4.py').read().split("if '-o' in sys.argv")[0])
I=lambda c,a:struct.unpack('<i',rd(c,a,4))[0]
for c in cs:
    at=struct.unpack('<Q',rd(c,c.game+0x108,8))[0]
    caps=struct.unpack('<7I',rd(c,0x140000000+0x5c3808,28))
    print('copy',c.n,'caps',[hex(x) for x in caps],'indices',[I(c,at+0x667390+k*0x630) for k in range(7)])
    # vertices per element from the cloth list (state 1 = drawn): v = first number, q = second; near pieces are subdivided to v+q
    for e in (2,3,4,5):
        L=[]
        for i in range(0x300):
            r=rd(c,at+0x2700d4+i*0xe0,0x88)
            if struct.unpack_from('<I',r,0x44)[0]==1 and I(c,at+0xd14+i*0xd00)==e: L.append(struct.unpack_from('<I4xI',r))
        print('   element',e,'pieces',L,'vertices plain',sum((v+3)&~3 for v,q in L),'subdivided',sum((v+q+3)&~3 for v,q in L))
