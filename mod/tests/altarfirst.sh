#!/bin/sh
# altarfirst.sh: the first level's altar with a running party of four: fresh level, all four sing at the altar and step into the light; each sits in a place of their own, the vision begins for all,
# and in the vision everybody is alone, exactly in the middle of the picture. Pictures runtime/shots/altarfirst1..4.png: seated, 9 s and 18 s into the vision, and after it: everybody must sit in a place of their own again.
cd /d/DEV/JourneyTogether/mod/tests; R=../../runtime; for n in 1 2 3 4; do wc -l <$R/journey$n.log >$R/mark$n; sh lua.sh $n "game:QueueLevel('Level_Graveyard',true,true)"; done; sleep 12
for n in 1 2 3 4; do python put.py $n $(python -c "print(251.2+$n*.7)") 18.5 488 1 >/dev/null & done; wait; seen() { tail -n +$(($(cat $R/mark$1)+1)) $R/journey$1.log | grep -ac "$2"; }
for k in 1 2 3; do for n in 1 2 3 4; do [ $(seen $n "seated at") -ge 1 ] || python seek.py $n $(python -c "print(252.2+$n*.4)") 491 .4 8 >/dev/null & done; wait; python pad.py 1,2,3,4 B 2; sleep 4; [ $(seen 1 "vision begins") -ge 1 ] && break; done
sh views.sh >/dev/null 2>&1; cp $R/shots/all.png $R/shots/altarfirst1.png; sleep 6; for i in 2 3; do python check4.py .05 | cut -c1-36; sh views.sh >/dev/null 2>&1; cp $R/shots/all.png $R/shots/altarfirst$i.png; sleep 7; done
for i in $(seq 40); do [ $(seen 1 "vision is over") -ge 1 ] && break; sleep 2; done; sleep 5; python check4.py .05 | cut -c1-36; sh views.sh >/dev/null 2>&1; cp $R/shots/all.png $R/shots/altarfirst4.png
for n in 1 2 3 4; do tail -n +$(($(cat $R/mark$n)+1)) $R/journey$n.log | grep -a "place [0-9] of\|vision\|seated at\|crash\]" | cut -c1-90 | sed "s/^/$n: /"; done
