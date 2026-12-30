#!/bin/sh
# Two pairs (1-2, 3-4) in one party each: cut 1 and 4, report the time until every copy is connected again.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime
n() { cat $R/journey$1.log | grep -aEc "party\] (calling|answered)"; }
wait_pairs() { t0=$(date +%s); for t in $(seq $1); do ok=1; for c in 1 2 3 4; do [ $(n $c) -ge $2 ] || ok=0; done; [ $ok = 1 ] && { echo "$3: all connected after $(( $(date +%s)-t0 ))s"; return; }; sleep 1; done; echo "$3: NOT all connected after $1 s"; }
st() { for c in 1 2 3 4; do sh lua.sh $c 'out("ST multiplayer",game:playerBarn():IsMultiplayer())'; done; sleep 1; for c in 1 2 3 4; do grep -a "ST multi" $R/journey$c.log | tail -1; done; }
case $1 in
 invite) sh lua.sh 1 '@invite'; sh lua.sh 3 '@invite'; wait_pairs 40 1 invite; sleep 2; st;;
 cut) k=$(( $(n 1)+1 )); for c in 1 4; do sh lua.sh $c 'game:matchmaker():Disconnect()'; done; wait_pairs 55 $k reconnect; sleep 1; st;;
esac
