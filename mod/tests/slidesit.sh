#!/bin/sh
# slidesit.sh <level> [walk after, s] [idle first, s]: everybody sits idle, then the level changes and everybody runs at once: who slides without moving legs on somebody else's screen (anims.py), and which one-off movements were sent
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; sleep ${3:-0}; python posewatch.py 1 | cut -c1-120 | grep " me \| p " | head -8
for c in 1 2 3 4; do sh lua.sh $c "game:QueueLevel('Level_$1',true,true)" & done; wait; python posewatch.py 15 > $R/slidesit_pose.txt & python anims.py 15 > $R/slidesit.txt & python sitslide.py 15 > $R/slidesit2.txt & sleep ${2:-4}; for i in 1 2 3; do python pad.py 1,2,3,4 NONE 3 0 1; done; wait; grep "GLID\|gliding" $R/slidesit.txt; cat $R/slidesit2.txt
