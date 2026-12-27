"""muralsong.py <seconds> <singers|-> <x> <z>: the singers sing at once; each copy's murals, symbols and lit stones within 9 m of x,z are printed whenever they change."""
import sys,subprocess,time; sys.path.insert(0,'.')
from procmem import *; from found import state,bits
T,who,X,Z=float(sys.argv[1]),sys.argv[2],float(sys.argv[3]),float(sys.argv[4]); cs={n:C(n) for n in (1,2,3,4)}; S={}
for n,c in cs.items():
    b=c.q(c.g+0x1f0); S[n]=[]
    for p in struct.unpack('<2048Q',c.rd(b+0x38,16384))[:struct.unpack('<I',c.rd(b+0x4038,4))[0]]:
        if p:
            o=struct.unpack('<3f',c.rd(p+0x90,12))
            if (o[0]-X)**2+(o[2]-Z)**2<81: S[n].append(p)
    m=c.f(c.barn+0xc0,3); print('copy',n,'at',[round(v,1) for v in m],'stones',len(S[n]))
if who!='-': subprocess.Popen([sys.executable,'pad.py',who,'B','1.6'])
t0=time.time(); last={}
while time.time()-t0<T:
    for n,c in cs.items():
        d=c.q(c.g+0x170); m=state(c.rd(d,0x1400)); lit=''.join('.' if c.rd(p+0xa1,1)[0] else '#' if c.f(p+0x40)[0]>0 else '-' for p in S[n]); now=(lit,m[0],tuple(m[1]))
        if last.get(n)!=now: last[n]=now; print('%5.2f copy %d stones %s murals %s symbols %s'%(time.time()-t0,n,lit,bits(m[0]),[bits(v) for v in m[1] if v]))
    time.sleep(.03)
