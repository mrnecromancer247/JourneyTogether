"""beasts.py <level> <seconds> <creature>...: how far apart the same creature is in the running copies (metres), once a second; compares with copy 1, host/partner owner behind it."""
import sys,time,gzip,math; sys.path.insert(0,'.')
from fires import *
L,S=sys.argv[1],float(sys.argv[2]); b=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__DynamicNodeInstances.lua.gz'%L,'rb').read()).decode('latin1')
N={m[2].split('|')[-1]:m[1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"',b)}; W=sys.argv[3:]; A=tuple(n for n in (1,2,3,4) if os.path.exists(R+'pid%d'%n)); c={n:C(n) for n in A}
for n in A: tell(n,'@ptr '+' '.join(N[w] for w in W))
time.sleep(1); logs={n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read() for n in A}; Q={n:{w:int(re.findall(r'\[ptr\] %s (\w+)'%N[w],logs[n])[-1],16) for w in W} for n in A}
T=time.time(); top={}
while time.time()-T<S:
    for w in W:
        p={n:c[n].f(Q[n][w]+0x110,3) for n in A}; o=[c[n].rd(Q[n][w]+0x1258,1)[0] for n in A]; on=[c[n].rd(Q[n][w]+9,1)[0] for n in A]; d=[math.dist(p[A[0]],p[n]) for n in A]
        top.setdefault(w,[]).append(max(d)); print('%2.0f s %-13s at %s on %s owner %s apart %s'%(time.time()-T,w,[round(v) for v in p[A[0]]],on,o,[round(x,1) for x in d]))
    time.sleep(max(1,S/6))
print('greatest difference:',{w:round(max(v),1) for w,v in top.items()})
