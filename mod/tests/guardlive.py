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
    B=sorted((x[1],x[2]) for v in D.values() for x in v if x[0]>3); print(n,'more than 3 m apart in %d samples; from sample on (two a second), places in copies 1..4:'%len(B)); w=None
    for i,q in B:
        t=[tuple(round(c) for c in p) for p,_ in q]
        if w is None or i!=w[0]+1 or max(math.dist(a,b) for a,b in zip(t,w[1]))>30: print('   %d: %s'%(i,t))
        w=(i,t)
print(len(o),'samples')
