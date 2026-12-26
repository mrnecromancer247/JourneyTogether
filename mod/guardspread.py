"""guardspread.py <seconds>: how far apart the copies see each cave guardian (metres; worst and median), twice a second."""
import subprocess as S, sys, re, statistics as st
o=S.run([sys.executable,'carpets.py','Cave',sys.argv[1],'patrol_guardian:Creature1_G','Creature1_G7'],capture_output=True,text=True).stdout.strip().split('\n\n')
d={0:[],1:[]}; far={0:0,1:0}
for b in o:
    p=[[tuple(map(float,x.split())) for x in re.findall(r'\[(.*?)\]',l)] for l in b.split('\n')]
    for g in d: d[g].append(max(sum((a-c)**2 for a,c in zip(x[g],y[g]))**.5 for x in p for y in p))
for g,n in enumerate(('Creature1_G','Creature1_G7')): print(n,'copies apart: worst %.1f m, median %.1f m, last %.1f m, %d samples'%(max(d[g]),st.median(d[g]),d[g][-1],len(o)))
