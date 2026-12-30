# traveller 1..4 stand in the stream in turn; who of the four copies marks the sand on them
import struct,re,sys,time,subprocess; sys.path.insert(0,'.')
from procmem import *
ID=76561200079896576; G={n:C(n) for n in(1,2,3,4)}
def where(n,who):
    if n==who: return G[n].barn+0xb0
    t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); sl=[int(v,16) for v in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]
    if int(re.findall(r'game link goes to (\d+)',t)[-1])==ID+who: return G[n].barn+0x146f0
    for i in range(3):
        m=re.findall(r'slot %d (?:for (\d+)|released)'%i,t)
        if m and m[-1] and int(m[-1])==ID+who: return sl[i]
import random
for who in (1,2,3,4):
    D={n:where(n,who) for n in G}; hit={n:0 for n in G}; amt={n:0 for n in G}; tot=0; t0=time.time(); random.seed(1)
    while time.time()-t0<8:
        subprocess.run([sys.executable,'put.py',str(who),str(254.7+random.uniform(-.5,.3)),'27.9',str(107.1+random.uniform(-.5,.5)),'.05'],stdout=subprocess.DEVNULL)
        for _ in range(10):
            tot+=1
            for n,d in D.items():
                if d and G[n].rd(d+0xa024,1)[0]: hit[n]+=1
                if d and G[n].rd(d+0xa144,1)[0]: amt[n]+=1
            time.sleep(.03)
    print('traveller',who,'samples',tot,'sand',hit,'splash',amt,flush=True)
    subprocess.run([sys.executable,'put.py',str(who),str(256+who*.6),'28','110','.2'],stdout=subprocess.DEVNULL)
