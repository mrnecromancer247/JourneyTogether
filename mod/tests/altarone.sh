#!/bin/sh
# altarone.sh <level> <x> <y> <z> <controls element> <zone element> [seconds after loading]: fresh level; copy 1 sings at the altar, sits, stands up, walks off, sits again
cd /d/DEV/JourneyTogether/mod/tests; L=../../runtime/journey1.log; [ "$8" = noload ] || { for n in 1 2 3 4; do sh lua.sh $n "game:QueueLevel('Level_$1',true,true)" & done; wait; sleep ${7:-12}; }
for c in 1 2 3 4; do wc -l < ../../runtime/journey$c.log > ../../runtime/mark$c; done; P(){ python check4.py .05 | grep "^copy 1" | cut -c1-34; }; N(){ tail -n +$(($(cat ../../runtime/mark1)+1)) $L | grep -ac "seated at"; }
sit(){ [ $(N) -ge $1 ] || python seek.py 1 $2 $3 .35 14; }
python put.py 1 $2 $3 $4 1 >/dev/null; sleep 1; P; python pad.py 1 B 1.6; sleep 2.5; [ $(N) = 0 ] && sit 1 $2 $4; [ $(N) = 0 ] && { python pad.py 1 B 1.6; sleep 2.5; sit 1 $2 $4; }
[ $(N) = 0 ] && echo "DID NOT SIT" || echo SAT; sleep 2.8; P; echo "- stick back"; python watch.py 1 $1 2.6 "NONE .6 0 -1" $5 $6 | grep -v found; python pad.py 1 NONE 1.1 0 -1; echo "- walked"; P; sit 2 $2 $4; [ $(N) -ge 2 ] && echo "SAT AGAIN" || echo "NOT AGAIN"; P
grep -a "crash\|part the" ../../runtime/journey[1-4].log | tail -4 | cut -c12-90
