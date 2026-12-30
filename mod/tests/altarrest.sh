#!/bin/sh
# altarrest.sh <x> <y> <z>: after altarone.sh: 2, 3 and 4 start 2.5 m before the altar (smaller z) and WALK into its light; then a push of all sticks during the vision; what the seats logged since the marks
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; X=$1; Y=$2; Z=$3
for c in 2 3 4; do (python put.py $c $(python -c "print($X+($c-3)*.8, $Y, $Z-2.5)") .8 >/dev/null; sleep .5; python pad.py $c NONE .3 0 1 >/dev/null; python seek.py $c $X $Z .3 12) & done; wait; sleep 3
python pad.py 1,2,3,4 NONE 1 0 -1; sleep 1
for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "seated\|standing up\|up after\|vision\|back to\|crash" | cut -c1-90 | sed "s/^/  $c: /"; done
n=0; for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log > $R/w.txt; [ $(grep -ac 'vision begins' $R/w.txt) = 1 ] && [ $(grep -a -A99 'vision begins' $R/w.txt | grep -ac 'standing up') = 0 ] && n=$((n+1)); done
o=$(tail -n +$(($(cat $R/mark1)+1)) $R/journey1.log | grep -a "seated at\|standing up from\|vision begins" | cut -d' ' -f3 | tr '\n' ' '); echo "RESULT vision for $n of 4, copy 1: $o"
