#!/bin/sh
# Does a guest get moved to the host's level? ./pull.sh   copy 1 = host in Level_Cave; guests: 2 = title menu, 3 = pause menu of another level, 4 = game started by the invite
# Pictures: runtime/shots/pull_before.png, pull.png. Afterwards every guest walks a little ("walked").
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; S=D:/DEV/JourneyTogether/runtime/shots; sh stop.sh; rm -f $R/journey[1-4].log $R/JourneyTogether_save*
pic() { powershell -ExecutionPolicy Bypass -File shot.ps1 -Out $S >/dev/null; python -c "
from PIL import Image
o=Image.new('RGB',(1280,750))
for i in range($1): o.paste(Image.open(r'$S/shot%d.png'%(i+1)).resize((640,375)),(i%2*640,i//2*375))
o.save(r'$S/$2')"; }
powershell -ExecutionPolicy Bypass -File run.ps1 -Exe ${EXE:-Journey.exe} -Copies 3 -Friends 1-2_2-3 >/dev/null
for t in $(seq 30); do [ $(grep -al "console ready" $R/journey[1-3].log 2>/dev/null | wc -l) = 3 ] && break; sleep 1; done; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null; sleep 3
sh lua.sh 1 '@invite'; python pad.py 1,3 A 0.2; sleep 1.5; python pad.py 1,3 A 0.2; sleep 2; sh lua.sh 3 "game:QueueLevel('Level_Desert',true,true)"
sh lua.sh 1 "game:QueueLevel('Level_Cave',true,true)"; sleep 6; python pad.py 3 START 0.2; sleep 1; pic 3 pull_before.png; sh lua.sh 2 '@invite'
L=$(grep -a "party\] entered" $R/journey1.log | tail -1 | sed 's/.*entered //' | tr -d '\r'); D=$(python -c "print(int('$L',16))")
powershell -ExecutionPolicy Bypass -File run.ps1 -Exe ${EXE:-Journey.exe} -First 4 -Copies 4 -GameArgs "+connect_lobby $D" >/dev/null; sleep 4; powershell -ExecutionPolicy Bypass -File mute.ps1 >/dev/null
for t in $(seq 25); do grep -aq "on the level of\|crash" $R/journey4.log && break; sleep 1; done; sleep 2
at() { python check4.py 0.1 | grep "^copy" | cut -d'|' -f1; }; at > $R/a.txt; python pad.py 2,3,4 NONE 1.2 0 1; at > $R/b.txt; echo "walked:"; paste -d' ' $R/a.txt $R/b.txt; pic 4 pull.png
for c in 1 2 3 4; do echo "copy $c"; grep -aE "my level|going to|on the level|\[save\]|by invite|failed|crash" $R/journey$c.log; done; python check4.py 0.2 | cut -c1-250
