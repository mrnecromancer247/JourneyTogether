"""guardlive.py <seconds>: distance between the copies' Cave guardians, counted apart for samples where they are switched on in all copies, off in all, or differ."""
import subprocess as S,sys,re,math,collections
o=S.run([sys.executable,'carpets.py','Cave',sys.argv[1],'patrol_guardian:Creature1_G','Creature1_G7'],capture_output=True,text=True).stdout.strip().split('\n\n')
for g,n in enumerate(('first','second')):
    D=collections.defaultdict(list)
    for i,b in enumerate(o):
        q=[]
        for l in b.split('\n'):
            m=re.findall(r'\[([^\]]*)\] (\w+) owner',l)
            if len(m)>g: q.append((tuple(map(float,m[g][0].split())),m[g][1]))
        if len(q)<4: continue
        st={s for _,s in q}; k=st.pop() if len(st)==1 else 'differ '+'/'.join(s for _,s in q)
        D[k].append((max(math.dist(a[0],c[0]) for a in q for c in q),i,q))
    for k,v in D.items(): w=max(v); print(n,k,': %d samples, median %.1f m, worst %.1f m'%(len(v),sorted(x[0] for x in v)[len(v)//2],w[0]),[tuple(round(c) for c in p) for p,_ in w[2]] if w[0]>5 else '')
print(len(o),'samples')
