#!/bin/sh
# sitall.sh <copies, as "1 2 3 4">: bring these copies to the lit Desert altar and into its zone at the same time, then tell what the seats did (since the last mark of risetest.sh)
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime
sit() { n=$(grep -ac "seated at" $R/journey$1.log); sh tp.sh $1 247.2 77 720.3; sleep 1.5; python walk.py $1 247.2 720.3 .2 3 >/dev/null
 for i in 1 2 3 4 5; do [ $(grep -ac "seated at" $R/journey$1.log) -gt $n ] && return; python walk.py $1 $(echo "247.2 720.3|248.7 722.4|247.2 720.3|245 721|247.2 720.3" | cut -d'|' -f$i) .3 2 >/dev/null; done; }
for c in $1; do sit $c & done; wait
for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "seated\|standing up\|up after\|vision\|back to\|crash" | cut -c1-90 | sed "s/^/  $c: /"; done; python check4.py 0.05 | cut -c1-34
