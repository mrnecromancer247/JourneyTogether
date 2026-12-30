"""fires.py <level> <begin | end> [all]: begin: count from now which level elements start and stop in the four copies; end: print those that differ between the copies (all: also the equal ones).
Elements are named with their type; r/m behind the name: it looks at a region / at places."""
import sys,os,time,json,gzip,re; sys.path.insert(0,'.')
from procmem import *
def tell(n,s):
    f=R+'cmd%d'%n; e=time.time()+3
    while os.path.exists(f+'.lua') and time.time()<e: time.sleep(.02)
    open(f+'.tmp','w').write(s); os.replace(f+'.tmp',f+'.lua')
def info(L): return {m[1]:(m[2].split('|')[-1].replace('GARDENER','G'),m[3]) for m in re.finditer(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "(\w+)"',gzip.decompress(open('../../test/Data/Scripts/Level_%s/__TriggerInstances.lua.gz'%L,'rb').read()).decode('latin1'))}
def names(L):
    f=R+'names_%s.json'%L
    if os.path.exists(f): return {int(a):b for a,b in json.load(open(f)).items()}
    c=C(1); I=info(L); ids=list(I); log=R+'journey1.log'; n0=os.path.getsize(log)
    for i in range(0,len(ids),30): tell(1,'@ptr '+' '.join(ids[i:i+30])); (tell(1,'collectgarbage()') if i%120==90 else 0) # small portions: 200 at once overflowed the game's Lua memory and closed the copy
    time.sleep(.8); t=open(log,'rb').read()[n0:].decode('latin1'); r={}
    for m in re.finditer(r'\[ptr\] (\w+) (\w+)',t):
        p=int(m[2],16)
        if p and m[1] in I: r[struct.unpack('<H',c.rd(p+0x10,2))[0]]=(m[1],)+I[m[1]]
    json.dump(r,open(f,'w')); return r
def fires():
    for n in (1,2,3,4):
        if os.path.exists(R+'fires%d.txt'%n): os.remove(R+'fires%d.txt'%n)
        tell(n,'@fires')
    o={}; e=time.time()+4
    for n in (1,2,3,4):
        while not os.path.exists(R+'fires%d.txt'%n) and time.time()<e: time.sleep(.03)
        o[n]={int(a[0]):tuple(map(int,a[1:])) for a in (l.split() for l in open(R+'fires%d.txt'%n))}
    return o
WORLD=re.compile(r'Cloth|MoveObject|Crea|Paint|Grave|Elevator|Counter|Decoration|Destruct|Secret|Strand|Rail$|Branch|IfInRegion|EventOnShout|ChangeLevel|GrindToPos|Hijack|Jelly|Kite|Water|Swim|Wind|Dissolve|Grow|Spawn|Magnet|Glow|Attach|Break|Lift')
LAST={}
def report(L,o,every=False,skip=(),world=False,noise=()):
    """differences only: what started in some copies and not in others, or whose state has drifted apart since the last report"""
    N=names(L); out=0; hidden=0
    for i in sorted(o[1]):
        v=[o[n].get(i,(0,0,0,0)) for n in (1,2,3,4)]; st=[x[0] for x in v]; on=tuple(x[2:] for x in v); was=LAST.get(i); LAST[i]=on
        diff=len({min(s,1) for s in st})>1 or (len(set(on))>1 and on!=was); name=N.get(i,('','?','?'))
        if i in noise or name[2] in skip or not(diff or every and any(st)): continue
        if world and not WORLD.search(name[2]): hidden+=1; continue
        out+=1; print('%4d %-34s %-24s started %s on %s'%(i,name[1][:34],name[2],' '.join(map(str,st)),' '.join('%d%d'%x for x in on)))
    print('  ',out,'differ'if not every else 'started',', %d personal or helper ones not shown'%hidden if hidden else '')
if __name__=='__main__':
    L=sys.argv[1]; names(L)
    if sys.argv[2]=='begin':
        for n in (1,2,3,4): tell(n,'@trace')
        time.sleep(.4); fires()
    else: report(L,fires(),'all' in sys.argv)
