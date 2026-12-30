#!/bin/sh
# pullall.sh <copy> <level> <ChangeLevel element> [second copy, second element]: one copy leaves the level; everybody must arrive on the next one. Then places at the start and how near they stand
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/mark$c; done
python fire.py $1 $2 $3 & [ -n "$5" ] && python fire.py $4 $2 $5 & wait; sleep 1.2; [ -n "$PIC" ] && sh views.sh && cp $R/shots/all.png $R/shots/pull.png
for i in $(seq 24); do n=0; for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -aq "my level is [0-9]" && n=$((n+1)); done; [ $n = 4 ] && break; sleep 1; done; sleep ${SETTLE:-3}
for c in 1 2 3 4; do echo "copy $c: $(tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "leaves for\|leaving for\|my level\|place .\|own save written\|start place\|crash" | cut -c7-12,20-85 | tr '\n' '|')"; done
python check4.py 0.05 | python -c "
import re,sys,math
L=[l for l in sys.stdin if ' at [' in l]; P=[tuple(map(float,re.search(r'at \[([^\]]*)',l)[1].split(','))) for l in L]
for i,p in enumerate(P): print('copy',i+1,p,'sees',len(re.findall('sees [0-9]',L[i])))
D=[(round(math.dist(P[i],P[j]),2),i+1,j+1) for i in range(len(P)) for j in range(i)]; print('nearest two:',min(D),'OK' if min(D)[0]>=.8 else 'TOO CLOSE')"
