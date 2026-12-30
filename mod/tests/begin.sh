#!/bin/sh
# begin.sh: four small windows on the left monitor, a new journey from the title screen, one party. The opening then takes about 70 s.
cd /d/DEV/JourneyTogether/mod/tests; tasklist | grep -qi "^steam.exe" || { echo "STEAM IS NOT RUNNING: the copies would not form a party"; exit 1; }; R=../../runtime; sh stop.sh; rm -f $R/journey[1-4].log
powershell -ExecutionPolicy Bypass -File run.ps1 -Exe Journey.exe -Copies 4 -Friends 1-2_2-3_3-4 -W 720 -H 480 >/dev/null
for t in $(seq 25); do [ $(grep -al "console ready" $R/journey[1-4].log 2>/dev/null | wc -l) = 4 ] && break; sleep 1; done
powershell -ExecutionPolicy Bypass -File tile.ps1 -Monitor 1 -Go >/dev/null; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; sleep 3; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null
python pad.py 1,2,3,4 DOWN 0.15; sleep 1; python pad.py 1,2,3,4 A 0.2; sleep 1.5; python pad.py 1,2,3,4 A 0.2; sleep 6; for c in 1 2 3; do sh lua.sh $c '@invite'; sleep 1; done; sleep 2; python menupeek.py | cut -c1-34; python check4.py 0.05 | grep -o "copy . at\|sees .*" | cut -c1-30
