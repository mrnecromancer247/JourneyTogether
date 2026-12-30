#!/bin/sh
# cavehop.sh <seconds> <x,y,z>...: all four hop from point to point through the Cave, the time shared evenly; meanwhile how far apart the copies see the two guardians
cd /d/DEV/JourneyTogether/mod/tests; s=$1; shift; n=$#; (sh awake.sh $s >/dev/null 2>&1 &)
(for p in "$@"; do x=${p%%,*}; r=${p#*,}; y=${r%%,*}; z=${r#*,}; for c in 1 2 3 4; do sh tp.sh $c $((x+c-2)) $y $z; done; sleep $((s/n)); done) & python guardlive.py $s; wait
grep -a "guardian \(attack.*starts\|hits\)\|crash" ../../runtime/journey1.log | cut -c1-110 | tail -12; python check4.py 0.3 | cut -c1-60
