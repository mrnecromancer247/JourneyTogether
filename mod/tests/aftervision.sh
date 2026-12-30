#!/bin/sh
# aftervision.sh <picture>: wait till everybody can walk again after a vision (at most 50 s), then who sees whom where, and a picture
cd /d/DEV/JourneyTogether/mod/tests; P(){ python check4.py .05 | grep -oE '^copy . at \[[^]]*\]' | tr '\n' ' '; }
for i in $(seq 9); do a=$(P); python pad.py 1,2,3,4 NONE .5 0 1; sleep .6; b=$(P); python - "$a" "$b" <<'X' && break
import re,sys
f=lambda s:[[float(v) for v in m.split(',')] for m in re.findall(r'\[([^]]*)\]',s)]; a,b=f(sys.argv[1]),f(sys.argv[2]); m=[sum((x-y)**2 for x,y in zip(p,q))**.5 for p,q in zip(a,b)]; print('moved',[round(x,1) for x in m]); sys.exit(0 if len(m)==4 and min(m)>.4 else 1)
X
sleep 3; done; python check4.py .1 | grep -oE '^copy . at \[[^]]*\]|sees . via [a-z0-9]+ err mean [0-9.]+' | sed 's/ err mean/:/' | tr '\n' ' '; echo; python hosts.py | cut -c1-20 | tr '\n' ' '; echo; sh views.sh; cp ../../runtime/shots/all.png ../../runtime/shots/$1.png; grep -a "crash" ../../runtime/journey[1-4].log
