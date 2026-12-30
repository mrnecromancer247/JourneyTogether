#!/bin/sh
# guardwho.sh <copy>: that traveller stands in the open until a guardian hits it (up to 50 s); log lines and scarves
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; n0=$(cat $R/journey1.log | wc -l)
for c in 1 2 3 4; do [ $c = $1 ] || sh tp.sh $c $((240+c)) 62 678; done; sh tp.sh $1 234 62 706
for t in $(seq 40); do tail -n +$n0 $R/journey1.log | grep -aq "guardian attack.*starts on" && { sleep 9; break; }; sleep 1; done
for n in 1 2 3 4; do echo "copy $n: $(tail -n 60 $R/journey$n.log | grep -a 'guardian \(attack\|hits\)' | tail -3 | cut -c1-90 | tr '\n' ';')"; done; python maxscarf.py | tail -4 | cut -c1-95; grep -a "crash" $R/journey[1-4].log
