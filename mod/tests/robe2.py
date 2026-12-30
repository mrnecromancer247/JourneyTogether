"""robe2.py <copy>: what the pointers in a robe's record lead to."""
import sys; sys.argv=[sys.argv[0],sys.argv[1]]
import io,contextlib
with contextlib.redirect_stdout(io.StringIO()): exec(open('robe.py').read())
def show(tag,a,n=0x40):
    r=rd(a,n)
    if not r: print(tag,hex(a),'unreadable'); return
    print(tag,hex(a),'f32',np.round(np.frombuffer(r,'<f4')[:16],4).tolist()); print('    i32',np.frombuffer(r,'<i4')[:12].tolist(),'u16',np.frombuffer(r,'<u2')[:14].tolist())
for i in range(0x300):
    st,=struct.unpack('<i',rd(cb+0x270118+i*0xe0,4)); e,=struct.unpack('<i',rd(cb+0xd14+i*0xd00,4))
    if st!=1 or e not in (2,4): continue
    rec=rd(cb+0x270080+i*0xe0,0xe0); u=struct.unpack('<28Q',rec); print('== piece',i,'element',e)
    for j,v in enumerate(u):
        if 0x100000<v<0x7fffffffffff and rd(v,8): show(' rec+%02x'%(j*8),v)
    pc=rd(cb+0x80+i*0xd00,0xd00); U=struct.unpack('<%dQ'%(0xd00//8),pc)
    for j,v in enumerate(U):
        if 0x1000000<v<0x7fffffffffff and v&3==0 and rd(v,8): show(' piece+%x'%(j*8),v,0x30)
    print(' piece tail f32',np.round(np.frombuffer(pc[0xc00:],'<f4'),3).tolist())
    if e==4: break
