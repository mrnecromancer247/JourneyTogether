"""uv.py <copy>: texture coordinate range of every robe / scarf piece."""
import sys,io,contextlib
with contextlib.redirect_stdout(io.StringIO()): exec(open('robe.py').read())
from collections import Counter
for i in range(0x300):
    st,=struct.unpack('<i',rd(cb+0x270118+i*0xe0,4)); e,=struct.unpack('<i',rd(cb+0xd14+i*0xd00,4))
    if st not in(1,2) or e not in (2,3,4,5): continue
    rec=struct.unpack('<56i',rd(cb+0x270080+i*0xe0,0xe0)); b,n=rec[17],rec[21]
    uv=np.frombuffer(rd(cb+0x378080+b*8,n*8),'<f4').reshape(-1,2); p=np.frombuffer(rd(cb+0x2a0080+b*16,n*16),'<f4').reshape(-1,4)
    print('piece',i,'element',e,'state',st,'base',b,'n',n,'u %.3f..%.3f v %.3f..%.3f'%(uv[:,0].min(),uv[:,0].max(),uv[:,1].min(),uv[:,1].max()),'pos',np.round(p.min(0)[:3],1).tolist(),np.round(p.max(0)[:3],1).tolist(),'crc',hash(uv.tobytes())&0xffff)
