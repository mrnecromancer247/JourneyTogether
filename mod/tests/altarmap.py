"""altarmap.py <level> <element>: what leads to a level element (three steps up), and where its zone is."""
import gzip,re,sys,struct
lv,el=sys.argv[1:3]; t=''.join(gzip.decompress(open('../../test/Data/Scripts/Level_%s/__%sInstances.lua.gz'%(lv,k),'rb').read()).decode('latin1') for k in('Trigger','Clump')); P={}
for p in re.split(r'(?=ObjectName = ")',t):
    m=re.match(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"',p)
    if m: P[m[1]]=(m[2].split('|')[-1],(re.search(r'Type = "(\w+)"',p) or [0,'list'])[1],re.sub(r'\s+',' ',p[len(m[0]):]))
cur=[i for i,v in P.items() if v[0]==el]; seen=set(cur)
for d in range(int(sys.argv[3]) if len(sys.argv)>3 else 4):
    nx=[]
    for i in cur:
        for j,v in P.items():
            if i in v[2]:
                f=re.findall(r'(\w+) = Names\["%s"\]'%i,v[2]); print('  '*d+P[i][0],'<-',v[0],v[1],f if v[1]!='list' else '')
                if j not in seen: seen.add(j); nx.append(j)
    cur=nx
