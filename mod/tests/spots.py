"""spots.py <level> <copy> list | <first> <last> [quiet]: goes with one copy to the places where the level has something to touch or to sing at (flags, cloth, marks for songs, things that move),
the others stand four metres away (alone: they stay where they are); it touches, sings, and tells which level elements then differ between the four copies."""
import sys,subprocess,time,io,re,contextlib; sys.path.insert(0,'.')
L,A=sys.argv[1],int(sys.argv[2]); argv=sys.argv[:]
KIND=('EventOnShout','EventFromCloth','ProtoClothGlow','ProtoClothMagnetize','GrowCloth','GlowCloth','EventOnClothColor','EventOnProximity','FrozenCloth','JellyBob','AttachMarkerToCloth')
sys.argv=['where.py',L,*KIND]; s=io.StringIO()
with contextlib.redirect_stdout(s): exec(open('where.py').read())
P={}
for b in re.split(r'(?m)^## ',s.getvalue())[1:]:
    for m in re.finditer(r'(MarkerI|Deco) (\S+) @ (?:\[(.*?)\]|([\d., -]+))',b):
        p=None
        if m[4]: p=[float(x) for x in m[4].split(',')[:3]]
        else:
            q=re.search(r"'48: ([\d. -]+)'",m[3] or ''); p=[float(x) for x in q[1].split()] if q else None
        if p: P.setdefault(tuple(round(v) for v in p),[p,set()])[1].add(b.split()[0]+':'+m[2])
G=[]
for k_,(p,w) in sorted(P.items()):
    for g in G:
        if sum((a-b)**2 for a,b in zip(g[0],p))<36: g[1]|=w; break
    else: G.append([p,set(w)])
if argv[3]=='list':
    for i,(p,w) in enumerate(G): print(i,[round(v,1) for v in p],' '.join(sorted(w))[:150])
    sys.exit()
from fires import *; NOISE={'EventOnInterval','IfSecretSymbolsCollected','PlaySFXTrigger','RandomBranch','KillCameraTrigger','CameraTrigger'}|{x[2] for x in names(L).values() if re.search('Cam|SFX|Sound|Music|Fov|Reverb',x[2])}
fires(); time.sleep(6); q0=fires(); IDLE={i for i in q0[1] if any(q0[n].get(i,(0,))[0] for n in (1,2,3,4))}; contextlib.redirect_stdout(io.StringIO()).__enter__(); report(L,q0); sys.stdout=sys.__stdout__
run=lambda *a:subprocess.Popen([sys.executable,*map(str,a)],stdout=subprocess.DEVNULL)
for i in range(int(argv[3]),min(int(argv[4])+1,len(G))):
    p,w=G[i]; far=[n for n in (1,2,3,4) if n!=A]
    if 'alone' not in argv:
        q=[run('put.py',n,p[0]+dx,p[1]+.5,p[2]+dz,2.2 if 'hold' not in argv else 8) for n,(dx,dz) in zip(far,((4,0),(0,4),(-4,0)))]; time.sleep(3)
    fires(); run('put.py',A,p[0]+.5,p[1]+.3,p[2]+.5,1.6); time.sleep(.5); run('pad.py',A,'B','1.2').wait(); time.sleep(2.6); c=C(A); print('== %d %s %s; ended at %s'%(i,[round(v,1) for v in p],' '.join(sorted(w))[:110],[round(v,1) for v in c.f(c.barn+0xc0,3)])); report(L,fires(),'all' in argv,NOISE,'full' not in argv,IDLE); sys.stdout.flush()
