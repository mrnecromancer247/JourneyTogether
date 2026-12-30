import sys,io,contextlib
with contextlib.redirect_stdout(io.StringIO()): exec(open('robe.py').read())
np.set_printoptions(linewidth=250,suppress=True,precision=3)
for i in range(0x300):
    st,=struct.unpack('<i',rd(cb+0x270118+i*0xe0,4)); e,=struct.unpack('<i',rd(cb+0xd14+i*0xd00,4))
    if st!=1 or e!=2: continue
    rec=struct.unpack('<56i',rd(cb+0x270080+i*0xe0,0xe0)); b,n=rec[17],rec[21]
    uv=np.frombuffer(rd(cb+0x378080+b*8,n*8),'<f4').reshape(-1,2); p=np.frombuffer(rd(cb+0x2a0080+b*16,n*16),'<f4').reshape(-1,4)
    print('u rows'); print(uv[:,0].reshape(16,33)[:, ::4]); print('v rows'); print(uv[:,1].reshape(16,33)[:, ::4]); print('height'); print(p[:,1].reshape(16,33)[:, ::4]-p[:,1].min())
