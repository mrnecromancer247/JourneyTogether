"""found.py [clear <mural bits hex>]: murals and scarf symbols found by every running test copy, in memory and in its own save file; clear forgets murals and all symbols in memory (test copies only).
The game keeps this list over all journeys: "Begin" does not empty it. The file lacks the first 8 bytes of the memory."""
import sys,os,time; sys.path.insert(0,'.')
from procmem import *
k.WriteProcessMemory.argtypes=[ctypes.c_void_p]*3+[ctypes.c_size_t,ctypes.c_void_p]
def bits(v): return ','.join(str(i) for i in range(32) if v>>i&1) or '-'
def state(b): return struct.unpack_from('<I',b,0x30)[0],[struct.unpack_from('<I',b,0x5c+i*0x158)[0] for i in range(9)]
def show(n,c):
    d=c.q(c.g+0x170); m=state(c.rd(d,0x1400)); f='D:/DEV/JourneyTogether/test/JourneyTogether/saves/SAVE%d.BIN'%n; s=state(bytes(8)+open(f,'rb').read(0x1400)); p=c.barn+0xb0
    t=time.strftime('%H:%M:%S',time.localtime(os.path.getmtime(f)))
    print('copy',n,'scarf',c.rd(p+0x6c,4)[0],'| murals',bits(m[0]),'file',bits(s[0]),'| symbols',' '.join('%d:%s'%(i,bits(v)) for i,v in enumerate(m[1]) if v) or '-','file',' '.join('%d:%s'%(i,bits(v)) for i,v in enumerate(s[1]) if v) or '-','saved',t)
if __name__=='__main__':
    for n in (1,2,3,4):
        c=C(n)
        if 'clear' in sys.argv:
            h=k.OpenProcess(0x438,False,int(open(R+'pid%d'%n).read())); d=c.q(c.g+0x170)
            for a in [0x30]+[0x5c+i*0x158 for i in range(9)]: k.WriteProcessMemory(h,d+a,bytes(4),4,None)
        show(n,c)
