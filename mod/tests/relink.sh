#!/bin/sh
# After somebody leaves and comes back, does the game's own two-player link return for everybody? ./relink.sh <rounds>  (four copies in one party)
cd /d/DEV/JourneyTogether/mod/tests
for r in $(seq ${1:-3}); do c=$((r%3+2)); sh lua.sh $c '@leave'; sleep 2; sh lua.sh $((c-1)) '@invite'; ok=0
 for t in $(seq 20); do sleep 1; python pad.py 1,2,3,4 NONE 0.1 0.6 0; [ $(python mmstate.py | grep -c 'barn a0 00 00 01') = 4 ] && { ok=1; break; }; done
 [ $ok = 1 ] && echo "round $r: copy $c came back, all four linked after $t s" || { echo "round $r: copy $c came back, NOT all linked after 20 s"; python mmstate.py | cut -c1-60,200-; }; done
grep -ah 'crash\]' ../../runtime/journey[1-4].log
