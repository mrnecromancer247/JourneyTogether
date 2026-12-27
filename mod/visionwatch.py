"""visionwatch.py <seconds>: after the last one sits down at an altar: who sees whom, every change, until all visions are over. alone = partner taken over and far away, no extras."""
import sys,re,math,time; sys.path.insert(0,'.')
from procmem import *
c=[C(n) for n in(1,2,3,4)]; T=time.time(); last={}; over=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read().count('vision is over')
ov=[over(n) for n in(1,2,3,4)]; sh=[[int(x,16) for x in re.findall(r'players created: (\w+) (\w+) (\w+)',open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read())[-1]] for n in(1,2,3,4)]
while time.time()-T<float(sys.argv[1]):
    for n,x in enumerate(c,1):
        b=x.barn; f=x.rd(b+0xa0,6); d=math.dist(x.f(b+0xc0,3),x.f(b+0x14700,3)); ex=sum(x.rd(p-0x146f0+0xa2,1)[0] for p in sh[n-1]); s=(f[2],f[4],'near' if d<60 else 'far',ex)
        if last.get(n)!=s: print('%5.1f copy %d: %s (in sight %d, taken over %d, partner %s, extras %d) me %s'%(time.time()-T,n,'ALONE' if ex==0 and (s[2]=='far' or not(f[2] or f[4])) else 'sees others',*s,[round(v) for v in x.f(b+0xc0,3)]),flush=True); last[n]=s
    if all(over(n)>ov[n-1] for n in(1,2,3,4)): break
    time.sleep(.1)
