"""fishapart.py <level> <seconds>: how far apart the copies see EVERY creature of the level (0.25 s steps): inside the pairs and over the whole party; only those that move."""
import gzip,re,sys,time,math,subprocess as S; from procmem import *
lv,sec=sys.argv[1],float(sys.argv[2]); b=gzip.decompress(open('../../test/Data/Scripts/Level_%s/__DynamicNodeInstances.lua.gz'%lv,'rb').read()).decode('latin1')
N={m[1]:m[2].split('|')[-1] for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "Creature"',b)}; K=list(N); L={}; P={n:C(n) for n in (1,2,3,4)}
for n in P:
    for i in range(0,len(K),20): S.run(['sh','lua.sh',str(n),'@ptr '+' '.join(K[i:i+20])]); time.sleep(.35)
for n in P: t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); L[n]={k:int((re.findall(r'\[ptr\] %s (\w+)'%k,t) or ['0'])[-1],16) for k in K}
D={k:[] for k in K}; W={k:[] for k in K}; end=time.time()+sec
while time.time()<end:
    for k in K:
        if not all(L[n][k] for n in P): continue
        p=[P[n].f(L[n][k]+0x110,3) for n in P]; W[k].append(p); D[k].append((max(math.dist(p[0],p[1]),math.dist(p[2],p[3])),max(math.dist(a,c) for a in p for c in p)))
    time.sleep(.25)
tot=[]
for k in K:
    w=W[k]
    if not w or max(math.dist(w[0][j],x[j]) for x in w for j in range(4))<1: continue
    d=sorted(x[0] for x in D[k]); e=sorted(x[1] for x in D[k]); m=len(d)//2; tot.append(e[m]); q=w[-1]
    print('%-16s in pairs median %5.1f worst %5.1f | party median %5.1f worst %5.1f | led by %s | %s'%(N[k][-16:],d[m],d[-1],e[m],e[-1],'partner' if P[1].rd(L[1][k]+0x1258,1)[0] else 'host',[tuple(round(c) for c in p) for p in q]))
print('%d creatures move; party medians: %s'%(len(tot),' '.join('%.1f'%x for x in sorted(tot))))
