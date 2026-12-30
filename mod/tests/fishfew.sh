#!/bin/sh
# fishfew.sh <n> <friends> <inviting copies in order> [leadertest seconds and events]: a fresh party of n in the Desert frees the two companions and measures them; for instance fishfew.sh 3 1-2_2-3 "2 1" 30 8:1:kill
cd /d/DEV/JourneyTogether/mod/tests; N=$1; I="$3"; sh stop.sh; rm -f ../../runtime/pid[1-4]; W=720 H=480 sh scenario.sh Level_Desert $N $2 | tail -1; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null 2>&1
for c in $I; do sh lua.sh $c '@invite'; sleep 1.5; done; for c in $(seq $N); do sh tp.sh $c $((280+c*2)) 72 332; done; for i in $(seq 25); do [ $(python hosts.py 2>/dev/null | grep -c 'linked 1') -ge 2 ] && break; sleep 1; done
python fire.py 1 Desert Branch23_G1 Branch26_G; sleep 8; python hosts.py 2>/dev/null | cut -c1-27 | tr '\n' ' '; echo; shift 3; (sh awake.sh 75 >/dev/null 2>&1 &); python leadertest.py Desert ${1:-20} Creature18_G,Creature23_G $(shift; echo "$@") | cut -c1-250; grep -a "crash" ../../runtime/journey[1-4].log
