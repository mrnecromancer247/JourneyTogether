#!/bin/sh
# jitterbase.sh <with|without> [level]: two copies side by side, with the mod's several players or as the plain game, and jitter.py on both, standing and walking
cd /d/DEV/JourneyTogether/mod/tests; L=${2:-Desert}; [ $1 = without ] && export JT_NOMULTI=1; W=720 H=480 sh scenario.sh Level_$L 2 1-2_2-1 2>/dev/null | tail -1; powershell -ExecutionPolicy Bypass -File tile.ps1 -Go >/dev/null 2>&1; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null
[ $1 = with ] && sh lua.sh 1 '@invite'; sleep 14; grep -a "crash\]" ../../runtime/journey[12].log; for i in 1 2; do echo "== standing $i"; python jitter.py 4 1 2; echo "== walking $i"; python jitter.py 4 walk 1 2; done
