"""symstate.py: the chest and song symbols of every traveller in every running copy: number, the two draw flags, mesh and strength."""
import sys; sys.argv=[sys.argv[0],'0.05']
exec(open('check4.py').read().split("if '-o' in sys.argv")[0])
for c,(b,v) in zip(cs,views):
    for w,a in [('me',b+0xb0)]+[('%d %s'%(w,h),x) for w,(h,x) in sorted(v.items())]:
        m=rd(c,a,0x2300); I=lambda o:struct.unpack_from('<i',m,o)[0]; Q=lambda o:struct.unpack_from('<Q',m,o)[0]
        print('copy',c.n,'%-9s'%w,'num',I(0x74),'flags',m[0xd40],m[0x13e0],'mesh',hex(Q(0x7b0)),hex(Q(0xe50)),'pos chest',[round(x,1) for x in F(m,0x6f0+0x30,4)],'2240',hex(Q(0x2240)),'2238',hex(Q(0x2238)))
