#!/bin/sh
# guests.sh [seconds]: copy 1 (where it stands) invites 2, 2 invites 3, 3 invites 4; then: where is everybody, how far from the host, what does the log say
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; for c in 1 2 3 4; do wc -l < $R/journey$c.log > $R/n$c; done
sh lua.sh 1 '@invite'; sleep 1.5; sh lua.sh 2 '@invite'; sleep 1.5; sh lua.sh 3 '@invite'; sleep ${1:-14}; sh state.sh | cut -c1-100
for c in 1 2 3 4; do tail -n +$(($(cat $R/n$c)+1)) $R/journey$c.log | grep -aE "host|level|appears|begun|crash|FAULT" | cut -c1-120 | sed "s/^/$c: /"; done
