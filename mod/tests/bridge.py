"""bridge.py [level]: what builds the bridge on level two: counters, what raises them and where that is (read from the level's data)."""
import gzip,re,sys
D='../../test/Data/Scripts/Level_%s/'%(sys.argv[1] if len(sys.argv)>1 else 'Barrens'); rd=lambda f:gzip.decompress(open(D+f,'rb').read()).decode('latin1').replace('\r','')
T=rd('__TriggerInstances.lua.gz'); c=rd('__ClumpInstances.lua.gz'); O={}; A={}
for f in ('__TriggerInstances','__DynamicNodeInstances','__MarkerInstances','__SignInstances','__TimelineInstances'):
    for x in re.split(r'(?=\{ ObjectName = )',rd(f+'.lua.gz'))[1:]: A[re.search(r'"(\w+)"',x)[1]]=(f[2:8],x)
G={m[1]:re.findall(r'"(\w{32})"',m[2]) for m in re.finditer(r'ObjectName = "(\w{32})"[^{]*?Objects = \{([^}]*)',c)}
def nm(i):
    f,x=A[i]; n=re.search(r'GardenerName = "([^"]*)"',x); t=re.search(r'\bType = "(\w+)"',x); p=re.search(r'(?:Pos\w*|Translat\w*|Matrix|Transform) = \{([^}]*)',x)
    return (n[1].split('|')[-1] if n else i[:6])+':'+(t[1] if t else f)+(' @'+p[1].strip()[-70:] if p and f!='Trigge' else '')
def kids(i): return [j for u in dict.fromkeys(re.findall(r'"(\w{32})"',A[i][1])[1:]) for j in G.get(u,[u]) if j in A and j!=i]
P={}
for i in A:
    for j in kids(i): P.setdefault(j,[]).append(i)
def up(i,d,s=0):
    for p in P.get(i,[])[:4]:
        print('   '+'  '*s+'<-',nm(p)); d and up(p,d-1,s+1)
for i,(f,x) in A.items():
    if re.search(r'Type = "(EventOnCounterReached|IncrementCounterTrigger)"',x):
        print(nm(i),re.sub(r'\s+',' ',x.split('Vars')[1])[:200] if 'Vars' in x else ''); 
        if 'Increment' in x: up(i,3)
        else: print('   ->',[nm(j)[:60] for j in kids(i)][:10])
for i,(f,x) in A.items():
    if 'Type = "EventOnClothColor"' in x: print(nm(i),re.sub(r'\s+',' ',x.split('Vars')[1])[:170],'->',[nm(j)[:90] for j in kids(i)][:7])
