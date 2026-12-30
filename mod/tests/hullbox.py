"""hullbox.py <level> <hull or group id>...: bounding boxes of level zones."""
import gzip,re,struct,sys
D='../../test/Data/Scripts/Level_%s/'%sys.argv[1]; b=open(D+'HullInstances.lua.bin','rb').read(); c=gzip.decompress(open(D+'__ClumpInstances.lua.gz','rb').read()).decode('latin1')
def box(u):
    out=[]
    for m in re.finditer(u.encode(),b):
        i=m.end(); best=[]
        for o in range(i,i+600,4): # the vertices: x y z 0, all inside the world
            v=[]; p=o
            while p+16<=len(b):
                x,y,z,w=struct.unpack_from('<4f',b,p)
                if w!=0 or not(1<x<1500 and -50<y<1500 and 1<z<1500): break
                v.append((x,y,z)); p+=16
            if len(v)>len(best): best=v
            if len(v)>=4: break
        if best: out.append((tuple(round(min(k),1) for k in zip(*best)),tuple(round(max(k),1) for k in zip(*best)),len(best)))
    return out
if __name__=='__main__':
    for u in sys.argv[2:]:
        m=re.search(r'ObjectName = "'+u+r'"[^{]*\{([^}]*)',c)
        for k in ([u]+(re.findall(r'"(\w{32})"',m[1]) if m else [])): print(k[:8],box(k))
