#!/bin/sh
# door.sh begin (after finished.py): the first level anew for the whole party, up to the first steps (about 60 s)
# door.sh <copy that enters> <level number expected> <x> <z>: then one traveller WALKS into a door
# to a level (Graveyard; open for whoever has finished the game once: finished.py); on which level does everybody end, who sees whom
# doors: Desert 2 290.4 439.6, Canyon 3 293.6 465.0, Cave 4 279.7 488.6, Ruins 5 226.2 488.1, Mountain 6 211.7 463.9 (the lit circle, not the corner where.py prints)
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime
if [ "$1" = begin ]; then for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_Graveyard',true,true)" & done; wait; sleep 42
for t in 1 2 3; do python pad.py 1,2,3,4 NONE .1; sleep .5; python pad.py 1,2,3,4 DOWN .15; sleep 1; python pad.py 1,2,3,4 A .25; sleep 1.5; python pad.py 1,2,3,4 A .25; sleep 9
a=$(python check4.py .05 | cut -c1-34); python pad.py 1,2,3,4 NONE .8 0 1; b=$(python check4.py .05 | cut -c1-34); [ "$a" != "$b" ] && break; done; [ "$a" != "$b" ] && echo WALKING || echo "NOT WALKING"; echo "$b"; exit; fi
W=$1; N=$2; X=$3; Z=$4; for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/mark$c; done
# the door is a lit circle on a low platform inside a pavilion: start some 6 m off, on the pavilion's own floor (height about 14.4)
for o in ${OFF:+"$OFF"} "-5.4 -2.6" "-2.6 5.4" "5.4 2.6" "2.6 -5.4" "-6 0" "0 -6" "6 0" "0 6"; do set -- $o; P=$(python -c "print('%.1f 17 %.1f'%($X+$1,$Z+$2))"); python put.py $W $P .4 >/dev/null; sleep 1.2; Y=$(python check4.py .05 | sed -n ${W}p | grep -oE '\[[^]]*\]' | tr -d '[] ' | cut -d, -f2)
echo "start $P: floor $Y"; python -c "import sys; sys.exit(0 if 13.4<$Y<16.6 else 1)" && break; done; python check4.py .05 | cut -c1-34; sh views.sh; cp $R/shots/all.png $R/shots/door$N.png
python seek.py $W $X $Z .8 12
for i in $(seq 20); do ok=0; for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -aq "my level is $N" && ok=$((ok+1)); done; [ $ok = 4 ] && break; sleep 1; done; sleep 4
for c in 1 2 3 4; do echo "copy $c: $(tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "my level is\|leav\|going along\|fades here\|crash" | cut -c7-85 | tr '\n' ';')"; done; python check4.py .1 | grep -oE '^copy . at|sees . via [a-z0-9]+ err mean [0-9.]+' | tr '\n' ' '; echo; echo "$ok of 4 on level $N"
