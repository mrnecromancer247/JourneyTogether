"""lvl.py <level> <regex of element name or type> [depth]: elements of a level's script and, upwards, everything that starts them."""
import gzip,re,sys
D='../../test/Data/Scripts/Level_%s/'%sys.argv[1]; rd=lambda f:gzip.decompress(open(D+f,'rb').read()).decode('latin1'); I={}
for p in re.split(r'(?=ObjectName = ")',rd('__TriggerInstances.lua.gz')):
    m=re.match(r'ObjectName = "(\w+)"\s*, GardenerName = "([^"]*)"\s*, Type = "(\w+)"',p)
    if m: I[m[1]]=(m[2].split('|')[-1],m[3],re.sub(r'\s+',' ',p[m.end():]))
C=rd('__ClumpInstances.lua.gz'); G={m[1]:re.findall(r'"(\w{32})"',m[2]) for m in re.finditer(r'ObjectName = "(\w{32})"[^{]*?Objects = \{([^}]*)',C)}
nm=lambda i:I[i][0] if i in I else '{'+','.join(I[j][0] if j in I else j[:6] for j in G[i])[:200]+'}' if i in G else i[:8]
sub=lambda s:re.sub(r'[0-9a-f]{32}',lambda m:nm(m[0]),s)
def up(k,n,seen):
    ks=[k]+[g for g,l in G.items() if k in l]
    for j,v in I.items():
        if j!=k and any(x in v[2] for x in ks):
            print('   '*n+'<-',v[0],v[1],sub(v[2])[23:360]); 
            if j not in seen and n<int(sys.argv[3] if len(sys.argv)>3 else 2): up(j,n+1,seen|{j})
if __name__=='__main__':
    for k,v in I.items():
        if re.search(sys.argv[2],v[0]) or re.search(sys.argv[2],v[1]) or re.search(sys.argv[2],v[2][:400]) and sys.argv[2].startswith('M_'): print('##',v[0],v[1],sub(v[2])[23:400]); up(k,1,{k})
