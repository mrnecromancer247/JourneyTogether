#!/bin/sh
# fishtest.sh [seconds]: frees two small companions of the Desert (branches 23 and 26) beside the party and measures them in all copies (copies must be fresh, it waits for both pairs in Level_Desert)
cd /d/DEV/JourneyTogether/mod/tests; s=${1:-20}; (sh awake.sh $((s+20)) >/dev/null 2>&1 &)
for c in 1 2 3 4; do sh tp.sh $c $((280+c*2)) 72 332; done; for i in $(seq 30); do [ $(python hosts.py | grep -c 'linked 1') = 4 ] && break; sleep 1; done; python fire.py 1 Desert Branch23_G1 Branch26_G; sleep 12; python hosts.py | cut -c1-30 | tr '\n' ' '; echo
python fishapart.py Desert $s | grep -v "dt2:\|Creature3[4-9]\|Creature4[0-9]\|Creature5[0-7]"; python check4.py 0.2 | cut -c1-40; grep -a crash ../../runtime/journey[1-4].log
