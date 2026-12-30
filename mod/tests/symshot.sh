#!/bin/sh
# symshot.sh <name>: four copies on Level_Barrens face each other in a tight ring, and the camera of copy 1 goes round them: do the symbols on the chests show through whoever stands in front? Picture: runtime/shots/<name>.png
cd /d/DEV/JourneyTogether/mod/tests; at() { echo "$2" | cut -d'|' -f$1; }
for c in 1 2 3 4; do (sh tp.sh $c 254.8 28 $((529+c)); sleep 1.5; python walk.py $c $(at $c "254.8 530.6|254.8 533.4|253.4 532|256.2 532") .3 5) & done; wait
for c in 1 2 3 4; do python walk.py $c $(at $c "254.8 531.6|254.8 532.4|254.4 532|255.2 532") .12 3 & done; wait; sleep .5
for i in 0 1 2 3 4 5; do powershell -ExecutionPolicy Bypass -File shot.ps1 -Out D:/DEV/JourneyTogether/runtime/shots >/dev/null 2>&1; cp ../../runtime/shots/shot1.png ../../runtime/shots/sy$i.png; python pad.py 1 NONE .45 0 0 1 0; sleep .3; done
python -c "
from PIL import Image
o=Image.new('RGB',(1500,1000))
for i in range(6):
    im=Image.open('../../runtime/shots/sy%d.png'%i).convert('RGB'); w,h=im.size; o.paste(im.crop((int(w*.3),int(h*.3),int(w*.76),int(h*.92))).resize((500,500*int(h*.62)//int(w*.46))),((i%3)*500,(i//3)*500))
o.save('../../runtime/shots/$1.png')"
