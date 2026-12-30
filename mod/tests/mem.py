"""mem.py <copy> <pid>: compare local, remote and extra Dude objects of a running test copy."""
import ctypes,re,struct,sys
k=ctypes.WinDLL('kernel32'); k.OpenProcess.restype=ctypes.c_void_p; k.ReadProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
n,pid=int(sys.argv[1]),int(sys.argv[2]); log=open(f'D:/DEV/JourneyTogether/runtime/journey{n}.log',errors='replace').read()
h=k.OpenProcess(0x10,False,pid)
def rd(a,s):
    b=ctypes.create_string_buffer(s); k.ReadProcessMemory(h,a,b,s,None); return b.raw
g=int(re.findall(r'game object ([0-9A-F]+)',log)[-1],16); barn=struct.unpack('<Q',rd(g+0x1e0,8))[0]
ex=[int(x,16) for x in re.findall(r'players created: (\w+) (\w+)',log)[-1]]
D={'local':rd(barn+0xb0,0x14640),'remote':rd(barn+0x146f0,0x14640),'extra3':rd(ex[0],0x14640),'extra4':rd(ex[1],0x14640)}
F=lambda b,o,c=3:[round(x,2) for x in struct.unpack_from('<%df'%c,b,o)]
for nme,b in D.items(): print(nme,'pos',F(b,0x10),'vel',F(b,0x20),'matrix',F(b,0x6c0),'hidden',b[0x201c],'flags80',b[0x80:0x84].hex(),'1464',b[0x1464:0x1480].hex())
for nme,b in D.items(): print(nme,'scale',F(b,0x690,1),F(b,0x1430,1),'fade',F(b,0x1460),F(b,0x146c),'mesh@160',b[0x160:0x1f0].hex())
print('barn a0..a4',rd(barn+0xa0,5).hex())
if '-d' in sys.argv: # dwords equal in local and remote but different in extras
    a=[struct.unpack('<%dI'%(0x14640//4),D[x]) for x in ('local','remote','extra3')]; c=0
    for i in range(0x14640//4):
        l,r,e=a[0][i],a[1][i],a[2][i]
        if l==r!=e: print(hex(i*4),hex(l),hex(e)); c+=1
        if c>90: break
