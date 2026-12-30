#!/bin/sh
# Restart test copies, press Start, load a level: ./scenario.sh [level] [copies] [friends, e.g. 1-2_2-1]
cd /d/DEV/JourneyTogether/mod/tests; tasklist | grep -qi "^steam.exe" || { echo "STEAM IS NOT RUNNING: the copies would not form a party"; exit 1; }; LV=${1:-Level_Desert}; N=${2:-2}; R=../../runtime; ALL=$(seq -s, $N | sed 's/,$//')
rm -f $R/journey[1-4].log
powershell -ExecutionPolicy Bypass -File run.ps1 -Exe ${EXE:-Journey.exe.unpacked.exe} -Copies $N -Friends "$3" -W ${W:-1280} -H ${H:-720}
wait_all() { for t in $(seq $2); do grep -aq 'crash\]' $R/journey*.log && { echo CRASHED; grep -ah 'crash\]' $R/journey*.log | head -4; exit 1; }; ok=1; for c in $(seq $N); do grep -aq "$1" $R/journey$c.log || ok=0; done; [ $ok = 1 ] && return 0; sleep 1; done; echo "timeout: $1"; return 1; }
wait_all "console ready" 35 || exit 1; [ -n "$SOUND" ] || powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; sleep 4
[ -n "$SOUND" ] || powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null # once more: a sound session may open late
python pad.py $ALL A 0.2; sleep 1.5; python pad.py $ALL A 0.2; sleep 3
for c in $(seq $N); do sh lua.sh $c "game:QueueLevel('$LV',true,true)"; done
for t in $(seq 40); do ok=1; for c in $(seq $N); do [ $(grep -ac "dressed as" $R/journey$c.log) -ge 6 ] || { [ -n "$JT_NOMULTI" ] && grep -aq "CreateLobby\|JoinLobby" $R/journey$c.log; } || ok=0; done; grep -aq 'crash\]' $R/journey*.log && { echo CRASHED; grep -a 'crash\]' $R/journey*.log | head; exit 1; }; [ $ok = 1 ] && { echo "level ready"; exit 0; }; sleep 1; done; echo "timeout: level"; exit 1
