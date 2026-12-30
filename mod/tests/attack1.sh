#!/bin/sh
# attack1.sh: the first guardian of the Cave attacks (number 343) while all travellers "appear anew" every 3 s; then how it stands afterwards. All copies fresh in Level_Cave
cd /d/DEV/JourneyTogether/mod/tests; N=$(wc -l < ../../runtime/journey2.log); (sh awake.sh 60 >/dev/null 2>&1 &)
for c in 1 2 3 4; do sh tp.sh $c $((242+c)) 62 518; done; (sleep 3; python fire.py 1 Cave Branch3_G1; sleep 4; for i in 1 2 3 4 5 6 7 8 9 10 11 12; do for c in 1 2 3 4; do sh lua.sh $c '@again'; done; sleep 3; done) & python guardlive.py 56; wait
tail -n +$N ../../runtime/journey2.log | grep -a "guardian\|crash" | cut -c1-110; tail -n 200 ../../runtime/journey2.log | grep -ac appears; python carpets.py Cave 0 patrol_guardian:Creature1_G Creature1_G7 | cut -c1-200
