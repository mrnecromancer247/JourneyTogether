#!/bin/sh
# altarnet.sh "<delay jitter loss>" <copies that light it>: fresh Desert, its altar is lit in these copies, all four walk in; who sits, in whom the vision begins (runtime/net.txt)
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; echo "$1" > $R/net.txt; python pairs.py ${3:-Ruins} Desert | tail -1; for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/mark$c; sh tp.sh $c $((242+c)) 78 712; done; sleep 2.5; python pad.py 1,2,3,4 NONE 0.15 0 1
python fire.py $2 Desert Branch5_G >/dev/null; sleep 4; sh altar.sh "1 2 3 4" 244 78 718 >/dev/null; sleep ${4:-8}
for c in 1 2 3 4; do echo "net $1, lit in $2, copy $c: $(tail -n +$(($(cat $R/mark$c)+1)) $R/journey$c.log | grep -a "seated\|vision\|crash" | cut -c14-80 | tr '\n' ';')"; done
