#!/bin/sh
# joinfirst.sh [menu|film|late] [copies 2..4, each invites the next]: copy 2 (and the others) comes to copy 1 on the first level from its title menu.
# menu: both are in the party in the title menu, then copy 1 begins (the real session of 2026-12-30): both must see the opening film. film: copy 1 invites during its film. late: copy 1 has walked off, copy 2 must come beside it.
# hand: as late, but a person walks copy 1 (nothing is pressed there after the beginning); the invitation goes out once it is 6 m from the start.
# Picture runtime/shots/joinfirst-<case><copies>.png: both copies side by side at several moments.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; M=${1:-menu}; N=${2:-2}; case $N in 2) FR=1-2;; 3) FR=1-2_2-3;; 4) FR=1-2_2-3_3-4;; esac; sh stop.sh; rm -f $R/journey[1-4].log
powershell -ExecutionPolicy Bypass -File run.ps1 -Copies $N -Friends $FR -W 720 -H 480 >/dev/null; for i in $(seq 40); do sleep 1; [ $(cat $R/journey[1-4].log 2>/dev/null | grep -ac "console ready") -ge $N ] && break; done; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null 2>&1; sleep 6
begin() { python pad.py 1 DOWN .15; sleep 1; python pad.py 1 A .2; sleep 1.5; python pad.py 1 A .2; }
shoot() { t=0; F=""; for w in "$@"; do sleep $w; t=$((t+w)); sh views.sh >/dev/null 2>&1; cp $R/shots/all.png $R/shots/jf$t.png; F="$F $t"; done; }
case $M in
menu) for k in $(seq 2 $N); do sh lua.sh $((k-1)) '@invite'; for i in $(seq 15); do grep -aq "going to the level of" $R/journey$k.log && break; sleep 1; done; done; sleep 4; begin; shoot 1 5 8 10 14 14 14 12;;
film) begin; sleep 12; sh lua.sh 1 '@invite'; shoot 5 5 10 15 15 15 10;;
hand) begin; for i in $(seq 220); do python - <<'P' && break
import sys; sys.path.insert(0,'.')
from procmem import *
c=C(1); p=c.f(c.barn+0xc0,3); sys.exit(0 if 6<((p[0]-238)**2+(p[2]-150.1)**2)**.5<200 else 1)
P
sleep 1; done; echo "copy 1 has walked off"; sh lua.sh 1 '@invite'; shoot 4 4 6 8;;
late) begin; sleep 80; python seek.py 1 244 166 1 14; sleep 2; sh lua.sh 1 '@invite'; shoot 4 4 6 8;;
esac
python - $M $N $F <<'P'
import sys
from PIL import Image
F=sys.argv[3:]; FOUR=int(sys.argv[2])>2; H=370 if FOUR else 185; o=Image.new('RGB',(1300,H*((len(F)+1)//2)))
for i,t in enumerate(F): o.paste(Image.open('../../runtime/shots/jf%s.png'%t).crop((0,0,1300,2*H)).resize((650,H)),(i%2*650,i//2*H))
o.save('../../runtime/shots/joinfirst-%s%s.png'%tuple(sys.argv[1:3]))
P
rm -f $R/shots/jf[0-9]*.png; python check4.py .05; grep -a "going to\|beginning\|first level\|beside\|my level\|crash\]\|unexpected\|virtual" $R/journey[2-4].log | cut -d/ -f5- | cut -c1-120
