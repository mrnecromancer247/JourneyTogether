"""Record cloth/material fields of each copy's own and game-remote robe: own.py <file>; with two files prints what changed."""
import sys,pickle,struct
if len(sys.argv)==3:
    a,b=[pickle.load(open(f,'rb')) for f in sys.argv[1:]]
    for key in a:
        x,y=a[key],b.get(key)
        if y is None or len(x)!=len(y): print(key,'gone'); continue
        L=[]
        for k in range(0,len(x),4):
            if x[k:k+4]!=y[k:k+4]:
                u,v=struct.unpack_from('<f',x,k)[0],struct.unpack_from('<f',y,k)[0]; L.append('%x:%.3g>%.3g'%(k,u,v))
        print(key,len(L),' '.join(L[:60]))
    sys.exit()
outfile=sys.argv[1]; sys.argv=[sys.argv[0],'0.05']
exec(open('tint.py').read().split('for c,(b,v) in zip(cs,views):\n    at=')[0].split('sys.argv=[sys.argv[0]')[0]+"\n"+open('tint.py').read().split("'0.05']\n",1)[1].split('for c,(b,v) in zip(cs,views):\n    at=')[0])
r={}
for c,(b,v) in zip(cs,views):
    at=Q(c,c.game+0x108)
    for nm,d in [('me',b+0xb0),('game',b+0x146f0)]:
        r[c.n,nm,'state']=rd(c,d+0x50,0xb0)
        for j,q in enumerate(pieces(c,d)):
            i=(q-at-0x80)//0xd00; r[c.n,nm,'cloth%d'%j]=rd(c,q+0xc00,0x100); r[c.n,nm,'rec%d'%j]=rd(c,at+0x270080+i*0xe0,0xe0)
            r[c.n,nm,'top%d'%j]=rd(c,q,0x180)
pickle.dump(r,open(outfile,'wb'))
