"""frozen.py [seconds] [every]: Mountain: how warm the frozen cloths are in the four copies (count of warm strips / strips known to the simulation / all, per FrozenCloth element) and where their first strip hangs."""
import sys,time; sys.path.insert(0,'.')
from procmem import *
def strips(c):
    tb=c.q(c.g+0x258); n=struct.unpack('<I',c.rd(tb+0x4008,4))[0]; r=[]
    for i in range(n):
        t=c.q(tb+8+i*8)
        if not t or c.q(t)-c.b!=0x66bae8: continue
        l=c.q(t+0x48); a=c.q(l+8); s=[]
        for j in range(min(c.q(l+0x10),64)):
            o=c.q(a+j*8); g=c.q(o+0xf40) if o else 0
            for q in range(struct.unpack('<I',c.rd(g+0x91b0,4))[0] if g else 0):
                x=c.q(g+q*0x20); x=c.q(x+0x10) if x else 0; x=c.q(x+0x18) if x else 0
                if x: s.append(x)
        r.append((i,s))
    return r
def heat(c,x):
    w=c.q(c.g+0x108); i=(x-w-0x80)//0xd00+struct.unpack('<I',c.rd(w+0x666d60,4))[0]*0x300; e=c.rd(w+0x5e80a0+i*0xb0,0xb0); return struct.unpack_from('<f',e,0x78)[0],e[0xa1],struct.unpack_from('<4f',e,0x7c)
if __name__=='__main__':
    T=float(sys.argv[1]) if len(sys.argv)>1 else 0; D=float(sys.argv[2]) if len(sys.argv)>2 else 1; c=[C(n) for n in(1,2,3,4)]; s=[strips(x) for x in c]; e=time.time()+T
    while 1:
        for n,(x,r) in enumerate(zip(c,s)):
            print(n+1,[round(v) for v in x.f(x.barn+0xc0,3)],' '.join('%d:%s/%d/%d'%(i,sum(h[0]>.5 for h in H),sum(h[1]!=0 for h in H),len(H)) for i,H in((i,[heat(x,y) for y in l]) for i,l in r)),flush=True)
        if time.time()>=e: break
        time.sleep(D)
