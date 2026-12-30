#!/bin/sh
# awake.sh <seconds>: a small camera movement in all copies every 12 s, so that the game's own idle screen (title JOURNEY, everything stops) does not come up during a test
cd /d/DEV/JourneyTogether/mod/tests; end=$(($(date +%s)+$1)); s=0.3; while [ $(date +%s) -lt $end ]; do python pad.py 1,2,3,4 NONE 0.25 0 0 $s 0; s=$(python -c "print(-($s))"); sleep 12; done
