#!/bin/sh
# relaytest.sh: guardians in the Cave while travellers "appear anew" every 2 s: 25 s with the present relay of shared variables, then 25 s with the old one; restart afterwards, the old one leaves wrong places behind (copies must be in Level_Cave, none has moved on)
cd /d/DEV/JourneyTogether/mod/tests; (sh awake.sh 75 >/dev/null 2>&1 &)
for c in 1 2 3; do sh tp.sh $c $((241+c)) 62 678; done; sh tp.sh 4 232 62 655; sleep 1; python fire.py 1 Cave Branch7_G1; sleep 12
for way in new old; do
  [ $way = old ] && for c in 1 2 3 4; do sh lua.sh $c '@oldrelay'; done; sleep 1; echo "== $way relay"
  (for i in 1 2 3 4 5 6 7 8 9 10 11; do for c in 1 2 3 4; do sh lua.sh $c '@again'; done; sleep 2; done) & python guardlive.py 24; wait
done; grep -a "old relay\|crash" ../../runtime/journey[1-4].log | cut -d/ -f3
