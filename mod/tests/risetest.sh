#!/bin/sh
# risetest.sh [pics]: four copies at the Desert altar: 1 sits, stands up by the stick, walks off, sits again; then all sit, the vision must begin and nobody may stand up any more
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/mark$c; done
new() { tail -n +$(($(cat $R/mark$1)+1)) $R/journey$1.log | grep -a "pushing\|seated\|standing up\|up after\|vision\|crash" | cut -c1-90 | sed "s/^/  $1: /"; }
pos() { python check4.py 0.05 | grep "^copy $1" | cut -c1-34; }
sit() { sh tp.sh $1 247.2 77 720.3; sleep 1.5; python walk.py $1 247.2 720.3 .2 6; } # the game puts a traveller some metres beside the place asked for
python fire.py 1,2,3,4 Desert Branch2_G # what the song at the altar starts: its zone is switched on
sit 1; sleep 3; for i in 1 2 3 4 5 6; do tail -n +$(($(cat $R/mark1)+1)) $R/journey1.log | grep -aq seated && break; python pad.py 1 NONE .4 0 -1; sleep 1.6; done; sleep 3; pos 1; [ -n "$1" ] && sh views.sh && cp $R/shots/all.png $R/shots/rise0.png; echo "- stands up"; python pad.py 1 NONE .6 0 -1; sleep 2.5; pos 1; [ -n "$1" ] && sh views.sh && cp $R/shots/all.png $R/shots/rise1.png
python pad.py 1 NONE 1.5 0 -1; pos 1; echo "- sits again on foot"; python walk.py 1 247.2 720.3 .2 6; sleep 2; new 1; [ "$2" = short ] && exit
echo "- the others sit"; for c in 2 3 4; do sit $c & done; wait; sleep 2; python pad.py 1,2,3,4 NONE .6 0 -1; sleep 1; for c in 1 2 3 4; do new $c; pos $c; done
