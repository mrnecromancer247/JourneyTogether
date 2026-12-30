#!/bin/sh
# anew.sh [seconds|menu, if the title menu is on the screen already]: the running party begins the first level together: title, "Begin" (not "Continue": that loads everybody's own save), opening, first steps
cd /d/DEV/JourneyTogether/mod/tests; [ "$1" = menu ] || { for n in 1 2 3 4; do sh lua.sh $n "game:QueueLevel('Level_Graveyard',true,true)" & done; wait; wait; }; [ "$1" = menu ] || sleep ${1:-42}
sh views.sh; cp ../../runtime/shots/all.png ../../runtime/shots/title.png; python pad.py 1,2,3,4 DOWN .15; sleep 1; python pad.py 1,2,3,4 A .2; sleep 1.5; python pad.py 1,2,3,4 A .2; sleep 8
for i in 1 2 3 4 5 6 7 8; do a=$(python check4.py .05 | cut -c1-34); python pad.py 1,2,3,4 NONE .8 0 1; b=$(python check4.py .05 | cut -c1-34); [ "$a" != "$b" ] && break; sleep 3; done
[ "$a" != "$b" ] && echo WALKING || echo "NOT WALKING"; sh state.sh | grep -oE 'Level_[A-Za-z]+' | sort | uniq -c; python check4.py .05 | cut -c1-220; sh views.sh; cp ../../runtime/shots/all.png ../../runtime/shots/anew.png
python -c "
from PIL import Image
o=Image.new('RGB',(1300,370)); [o.paste(Image.open('../../runtime/shots/%s.png'%n).resize((650,370)),(x,0)) for n,x in(('title',0),('anew',650))]; o.save('../../runtime/shots/anew2.png')"
