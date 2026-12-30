"""watch.py <copy> <level> <seconds> <pad args or -> <element>...: print every change of started/running/may start (zones: inside too) of level elements while the copy is steered."""
import sys,time,subprocess; sys.path.insert(0,'.')
from procmem import *; from els import *
n=int(sys.argv[1]); lv=sys.argv[2]; T=float(sys.argv[3]); pad=sys.argv[4]; names=sys.argv[5:]; I={}
for ty in {re.sub(r'\d+(_\w+)?$','',x.split(':')[-1]) for x in names}: I.update({i:v for i,v in ids(lv,ty).items() if v[0] in names})
c=C(n); p={I[i][0]:a for i,a in ptrs(n,I).items()}; print('found',sorted(p)); last={}; t0=time.time(); proc=None if pad=='-' else subprocess.Popen([sys.executable,'pad.py',str(n)]+pad.split(),stdout=subprocess.DEVNULL)
pp=None
while time.time()-t0<T:
    for k_,a in p.items():
        b=c.rd(a,0x70); s=(b[8],b[9],b[10])+((b[0x62],) if k_.startswith('EventFromRegion') else ())
        if last.get(k_)!=s: print('%5.2f s %-28s %s'%(time.time()-t0,k_,s)); last[k_]=s
    q=[round(x,1) for x in c.f(c.barn+0xc0,3)]
    if q!=pp and (pp is None or time.time()-tp>.4): print('%5.2f s at %s'%(time.time()-t0,q)); pp=q; tp=time.time()
    time.sleep(.012)
