#!/bin/sh
# altar.sh <copies "1 2"> <x> <y> <z>: bring copies near an altar's place and walk into its zone; then show what the seats logged since the marks
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; X=$2; Y=$3; Z=$4
sit() { sh tp.sh $1 $X $Y $Z; sleep 1.2; python seek.py $1 $X $Z .35 14; }
for c in $1; do sit $c & done; wait
for c in 1 2 3 4; do tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "seated\|standing up\|up after\|vision\|back to\|crash\|pushing" | cut -c1-100 | sed "s/^/  $c: /"; done; python check4.py 0.05 | cut -c1-36
