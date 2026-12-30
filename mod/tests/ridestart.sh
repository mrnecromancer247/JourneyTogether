#!/bin/sh
# ridestart.sh [old]: four fresh copies in the Desert sit at its altar until the vision is over; "old": with the old relay (each pair leads its own creatures). Then run ride.py
cd /d/DEV/JourneyTogether/mod/tests; sh four.sh Level_Desert 1 >/dev/null 2>&1; for i in $(seq 20); do [ $(python hosts.py | grep -c 'linked 1') = 4 ] && break; sleep 1; done
[ "$1" = old ] && for c in 1 2 3 4; do sh lua.sh $c '@oldrelay'; done; timeout 50 sh seatall.sh 247.3 75.8 720.5 | tail -1; grep -a "old relay\|crash" ../../runtime/journey[1-4].log | cut -d/ -f3 | cut -c1-70
