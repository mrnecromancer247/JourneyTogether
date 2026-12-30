"""colournet.py "<delay> <jitter> <loss>"...: robe colours on a bad network. Every step: wishes are given at the same moment, then: own colour of each copy, what the other three really draw on it, no colour but red twice."""
import re,sys,time,subprocess; sys.path.insert(0,'.')
from procmem import *
ID=76561200079896576
log=lambda n:open(R+'journey%d.log'%n,encoding='utf8',errors='replace').read()
def state():
    own={};see={}
    for n in (1,2,3,4):
        t=log(n); own[n]=0
        for m in re.finditer(r'\[party\] (?:I choose colour (\d)|(colour \d belongs to)|robe colour (\d))',t): own[n]=0 if m[2] else int(m[1] or m[3])
        drawn={int(q):int(c) for q,c in re.findall(r'player (\d) wears outfit \d+, colour (\d)',t)}
        p=int(re.findall(r'game link goes to (\d+)',t)[-1])-ID; see[n,p]=drawn.get(3)
        for i in range(3):
            m=re.findall(r'slot %d (?:for (\d+)|released)'%i,t)
            if m and m[-1]: see[n,int(m[-1])-ID]=drawn.get(i)
    return own,see
def bad(own,see):
    b=['copy %d draws %d in %s, it wears %d'%(n,o,c,own[o]) for (n,o),c in see.items() if (c or 0)!=own[o]]
    if len(see)!=12: b.append('only %d of 12 seen'%len(see))
    l=[c for c in own.values() if c]; return b+(['TWO IN ONE COLOUR'] if len(l)!=len(set(l)) else [])
def lua(d): [p.wait() for p in [subprocess.Popen(['sh','lua.sh',str(n),c]) for n,c in d.items()]]
def wish(*w): lua({n+1:'@colour %d'%c for n,c in enumerate(w) if c is not None})
def step(name,limit=9):
    t=time.time(); time.sleep(1.2); ok=None
    while time.time()-t<limit:
        s=state(); b=bad(*s)
        if b: ok=None
        elif ok is None: ok=time.time()
        elif time.time()-ok>1.5: break
        time.sleep(.2)
    print('  %-34s wears %s %s'%(name,list(s[0].values()),'all agree after %.1f s'%(ok-t) if ok and not b else 'FAIL '+'; '.join(b)),flush=True)
for net in sys.argv[1:]:
    open(R+'net.txt','w').write(net); time.sleep(1.5); print('net',net)
    wish(0,0,0,0); step('all red'); wish(0,1,2,3); step('three colours at once'); wish(0,0,0,0); step('all red again')
    wish(1,1,1,1); step('all four grab colour 1'); wish(0,0,0,0); step('all red again'); wish(2,2,3,3); step('2,2,3,3 at once')
    wish(0,0,0,0); step('all red again'); wish(0,1,2,3); step('three colours'); lua({3:'@leave'}); time.sleep(2); lua({2:'@invite'}); step('copy 3 left and came back',14)
open(R+'net.txt','w').write('0 0 0')
