#!/bin/sh
# ledge.sh <copies, e.g. 1,2,3,4> <picture name> [times] [gap: seconds between one and the next, 0 = all at once]: the title scene at the first symbol of the first level, each time on a freshly loaded level. The copies are one party (trio.sh start Level_Graveyard);
# AT_X, AT_Y, AT_Z, STEP (between neighbours): another place to begin from, e.g. 279.6 38 311 .7: the first symbol, where the scarf is given.
# they are put on the slope below the ledge and walk up, and the scene must lead each one to a place of their own. Picture runtime/shots/<name>.png: after the scene.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; L=$(echo $1 | tr , ' ')
for k in $(seq ${3:-1}); do i=0; for n in $L; do wc -l <$R/journey$n.log >$R/mark$n; sh ./lua.sh $n "game:QueueLevel('Level_Graveyard',true,true)" & done; wait; sleep 9
for n in $L; do sh tp.sh $n $(python -c "print(${AT_X:-244}+$i*${STEP:-1})") ${AT_Y:-47} ${AT_Z:-209}; i=$((i+1)); done; sleep 2; echo "-- start $k"; python check4.py .05 | cut -c1-34; if [ "${4:-0}" = 0 ]; then python pad.py $1 NONE 5 0 1; else for n in $L; do python pad.py $n NONE 5 0 1; sleep $4; done; fi; sleep 2; python check4.py .05 | cut -c1-34
for n in $L; do echo "copy $n: $(tail -n +$(cat $R/mark$n) $R/journey$n.log | grep -a "scene place\|crash\]" | cut -c1-80)"; done; done
sleep ${WAIT:-24}; sh views.sh >/dev/null 2>&1; cp $R/shots/all.png $R/shots/$2.png
