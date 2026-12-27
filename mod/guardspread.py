"""guardspread.py <seconds> [level creature...]: how far apart the copies see each guardian (metres; worst, median, last), twice a second, and its path in copy 1. Default: the two guardians of the Cave."""
import subprocess as S, sys, re, statistics as st
lv=sys.argv[2] if len(sys.argv)>2 else 'Cave'; names=sys.argv[3:] or ['patrol_guardian:Creature1_G','Creature1_G7']
o=S.run([sys.executable,'carpets.py',lv,sys.argv[1],*names],capture_output=True,text=True).stdout.strip().split('\n\n')
d=[[] for _ in names]; w=[[] for _ in names]
for b in o:
    p=[[tuple(map(float,x.split())) for x in re.findall(r'\[(.*?)\]',l)] for l in b.split('\n')]
    for g in range(len(names)): d[g].append(max(sum((a-c)**2 for a,c in zip(x[g],y[g]))**.5 for x in p for y in p)); w[g].append(p[0][g])
for g,n in enumerate(names):
    print(n,'copies apart: worst %.1f m, median %.1f m, last %.1f m, %d samples'%(max(d[g]),st.median(d[g]),d[g][-1],len(o)))
    if len(sys.argv)>2: print('   path:',' '.join('%.0f,%.0f,%.0f'%x for x in w[g][::max(1,len(o)//10)]))
