#!/bin/sh
# oneby.sh <level> <seconds between> <copy>...: the copies enter a level one after another, in this order; then says which place everybody got and how near they stand (needs 0.8 m or more)
cd /d/DEV/JourneyTogether/mod/tests; l=$1; gap=$2; shift 2; for c in 1 2 3 4; do wc -l < ../../runtime/journey$c.log > ../../runtime/mark$c; done
for c in "$@"; do sh lua.sh $c "game:QueueLevel('Level_$l',true,true)" >/dev/null; sleep $gap; done; sleep ${SETTLE:-14}
for c in 1 2 3 4; do echo "copy $c: $(tail -n +$(($(cat ../../runtime/mark$c)+1)) ../../runtime/journey$c.log | grep -a "place . for me\|crash" | tail -2 | cut -c14-90 | tr '\n' '|')"; done
python check4.py 0.05 | python -c "
import re,sys,math
P=[tuple(map(float,re.search(r'at \[([^\]]*)',l)[1].split(','))) for l in sys.stdin if ' at [' in l]
for i,p in enumerate(P): print('copy',i+1,p)
D=[(round(math.dist(P[i],P[j]),2),i+1,j+1) for i in range(len(P)) for j in range(i)]; print('nearest two:',min(D),'OK' if min(D)[0]>=.8 else 'TOO CLOSE')"
