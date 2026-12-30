"""zones.py <level> <copy> list | <first> <last>: one copy walks into every zone of the level that starts something in the world; the others stay where they are.
"!!" = the game's own partner of that copy saw it and the host of the other pair did not (or the other way round): a fault of the mod. Without it: the game's own way.
Zones that lead out of the level or to the altar scene are left out (x in the list)."""
import sys,subprocess,time,io,re,contextlib; sys.path.insert(0,'.')
L,A=sys.argv[1],int(sys.argv[2]); av=sys.argv[:]
sys.argv=['chain.py',L,'zzz']; 
with contextlib.redirect_stdout(io.StringIO()): exec(open('chain.py').read())
CH=R
from fires import *; sys.argv=['hullbox.py',L]
with contextlib.redirect_stdout(io.StringIO()): import hullbox
ty=lambda h:re.search(r'Type = "(\w+)"',O[h])[1]
def down(h,d=4,seen=None):
    seen=seen if seen is not None else set()
    if d and h not in seen:
        seen.add(h)
        for _,y in CH[h]: down(y,d-1,seen)
    return seen
Z=[]
for h in O:
    if ty(h) not in('EventFromRegion','IfInRegion','EventFromEmptyRegion'): continue
    w={ty(x) for x in down(h)}-{ty(h)}; world={x for x in w if WORLD.search(x)}-{'Branch'}
    if not world: continue
    u=re.search(r'(?:hulls|region|regions|hull|activationRegion) = Names\["(\w+)"\]',O[h])
    if not u: continue
    u=u[1]; m=re.search(r'ObjectName = "'+u+r'"[^{]*\{([^}]*)',hullbox.c); B=[x for k_ in [u]+(re.findall(r'"(\w{32})"',m[1]) if m else []) for x in hullbox.box(k_)]
    if B: Z.append((B[0][0],B[0][1],{nm(h)},world,bool(w&{'ChangeLevel','NetworkDisconnect','InitLocalDude','CutsceneCam'})))
G=[]
for z in sorted(Z,key=lambda z:(z[0][2],z[0][0])):
    for g in G:
        if all(abs((g[0][i]+g[1][i])-(z[0][i]+z[1][i]))<4 for i in range(3)): g[2].update(z[2]); g[3].update(z[3]); g[4]|=z[4]; break
    else: G.append([z[0],z[1],set(z[2]),set(z[3]),z[4]])
if av[3]=='list':
    for i,(a,b_,n,w,x) in enumerate(G): print(i,'x' if x else ' ',[round((p+q_)/2) for p,q_ in zip(a,b_)],[round(q_-p) for p,q_ in zip(a,b_)],' '.join(sorted(n))[:60],'>',' '.join(sorted(w))[:80])
    sys.exit()
fires(); time.sleep(5); q0=fires(); IDLE={i for i in q0[1] if any(q0[n].get(i,(0,))[0] for n in (1,2,3,4))}; N=names(L); M={1:2,2:1,3:4,4:3}[A]; X={1:3,2:4,3:1,4:2}[M]; seen={}; T=time.time(); SUM={}
for i in range(int(av[3]),min(int(av[4])+1,len(G))):
    a,b_,n,w,x=G[i]
    if x and 'exits' not in av: continue
    if time.time()-T>68: print('stopped before',i); break
    fires(); subprocess.run([sys.executable,'put.py',str(A)]+['%.2f'%v for v in ((a[0]+b_[0])/2,a[1]+min(1.5,(b_[1]-a[1])/2),(a[2]+b_[2])/2,.9)],stdout=subprocess.DEVNULL); time.sleep(1.4); o=fires(); r=[]
    for e in o[1]: SUM[e]=[a_+min(o[c].get(e,(0,))[0],1) for a_,c in zip(SUM.get(e,[0]*4),(1,2,3,4))]
    for e in sorted(o[1]):
        s=[min(o[c].get(e,(0,))[0],1) for c in (1,2,3,4)]; k_=N.get(e,('','?','?'))
        if e in IDLE or not any(s) or not WORLD.search(k_[2]): continue
        r.append(('!! ' if s[M-1]!=s[X-1] else '   ')+'%s %s %s'%(k_[1],k_[2],''.join(map(str,s))))
    print('== %d %s %s'%(i,[round((p+q_)/2) for p,q_ in zip(a,b_)],' '.join(sorted(n))[:70]),'| %d started, %d suspicious'%(len(r),sum(y[0]=='!' for y in r)))
    for y in r:
        if ('steps' in av and y[0]=='!') or 'all' in av: print('    ',y)
    sys.stdout.flush()
time.sleep(4); o=fires()
for e in o[1]: SUM[e]=[a_+min(o[c].get(e,(0,))[0],1) for a_,c in zip(SUM.get(e,[0]*4),(1,2,3,4))]
print('OVER THE WHOLE WALK, never in one of the partner / the other pair:')
for e,s in sorted(SUM.items()):
    k_=N.get(e,('','?','?'))
    if e not in IDLE and WORLD.search(k_[2]) and (s[M-1]>0)!=(s[X-1]>0): print('   !!',k_[1],k_[2],'steps with it, copies 1-4:',s)
