"""net.py "<delay> <jitter> <loss>"...: for each kind of network (one way ms, up to ms more, percent; runtime/net.txt): all four walk, jump and sing; how far the seen friends are
from the real ones (lag in metres and the biggest jump between two looks), whether everybody stays linked and whether everybody's song charges the others. The glow differs between screens at 6-7 m from the singer; whether songs arrive is counted by songreach.py."""
import struct,re,sys,time,subprocess,math; sys.path.insert(0,'.')
from procmem import *
ID=76561200079896576; G={n:C(n) for n in(1,2,3,4)}
def who():
    W={}
    for n in G:
        t=open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read(); sl=[int(v,16) for v in re.findall(r'players created: (\w+) (\w+) (\w+)',t)[-1]]
        if G[n].rd(G[n].barn+0xa2,1)[0]: W[n,int(re.findall(r'game link goes to (\d+)',t)[-1])-ID]=G[n].barn+0x146f0
        for i in range(3):
            m=re.findall(r'slot %d (?:for (\d+)|released)'%i,t)
            if m and m[-1]: W[n,int(m[-1])-ID]=sl[i]
    return W
def home(): [p.wait() for p in [subprocess.Popen([sys.executable,'put.py',str(n),*map(str,(HOME[0]+(n%2)*.8,HOME[1],HOME[2]+(n//2)*.8)),'.4'],stdout=subprocess.DEVNULL) for n in G]]; time.sleep(1.5)
HOME=G[1].f(G[1].barn+0xc0,3); own={}
pad=lambda *a:subprocess.Popen([sys.executable,'pad.py',*map(str,a)],stdout=subprocess.DEVNULL)
for net in sys.argv[1:] or ['0 0 0','60 0 0','60 40 2','100 100 5']:
    open(R+'net.txt','w').write(net); time.sleep(2.5); home(); W=who(); err={k:[] for k in W}; jump={k:0 for k in W}; last={}; own.clear(); mine={}; glow={k:0 for k in W}; t0=time.time(); ps=[]; step=-1
    while time.time()-t0<12:
        s=int((time.time()-t0)/1.5)
        if s!=step:
            step=s; x,y=[(0,1),(1,0),(0,-1),(-1,0)][s%4]
            for n in G: ps.append(pad(n,['NONE','NONE','B','A'][s%4],1.4,x,y))
        for k,d in W.items():
            n,o=k; a=G[n].f(d+0x10,3)
            if math.dist(a,last.get(k,a))>2: time.sleep(.004); a=G[n].f(d+0x10,3) # the mod lends the partner's place to another traveller for a moment inside a frame; looked at again it is right
            b=G[o].f(G[o].barn+0xc0,3); err[k].append(math.dist(a,b)); m=math.dist(a,last.get(k,a)); jump[k]=max(jump[k],m)
            last[k]=a; own[k]=b; mine[o]=max(mine.get(o,0),G[o].f(G[o].barn+0xb0+0x144c,1)[0]); glow[k]=max(glow[k],G[n].f(d+0x144c,1)[0])
        time.sleep(.02)
    [p.wait() for p in ps]; e=sorted(x for v in err.values() for x in v); link=[G[n].rd(G[n].barn+0xa2,1)[0] for n in G]
    g=sorted(err[k][len(err[k])//2] for k in W)
    print('net %-10s | sees %d of 12 | linked %s | behind: median %.2f m, 95%% %.2f, worst %.2f | biggest jump %.2f m | glows seen %d of %d'%(net,len(W),link,e[len(e)//2],e[int(len(e)*.95)],e[-1],max(jump.values()),sum(v>.3 for v in glow.values()),3*sum(v>.3 for v in mine.values())),flush=True)
    if min(glow.values())<=.3: print('   unseen glow (screen, traveller): brightest',{k:round(v,2) for k,v in glow.items() if v<=.3},'| on their own screens',{k:round(v,2) for k,v in mine.items()},flush=True)
open(R+'net.txt','w').write('0 0 0')
