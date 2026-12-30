#!/bin/sh
# backshots.sh <name> [first] [last]: after "everybody sits" waits <first> seconds, then takes a picture of the four copies every 3 s up to <last>; runtime/shots/back-<name>.png, one row per moment:
# the moment the altar comes back into view after the vision must already show all four, each in a place of their own.
cd /d/DEV/JourneyTogether/mod/tests; S=../../runtime/shots; [ ${3:-76} = 0 ] || rm -f $S/bk-*.png; t0=$(date +%s); while :; do t=$(($(date +%s)-t0)); [ $t -ge ${3:-76} ] && break; if [ $t -ge ${2:-25} ]; then sh views.sh >/dev/null 2>&1; cp $S/all.png $S/bk-$(printf %03d $t).png; sleep 1.5; else sleep 1; fi; done
python - $1 <<'P'
import glob,sys
from PIL import Image,ImageDraw
S='../../runtime/shots/'; f=sorted(glob.glob(S+'bk-*.png')); w,h=325,185; c=4; o=Image.new('RGB',(w*c,h*((len(f)+c-1)//c)))
for i,p in enumerate(f):
    im=Image.open(p).convert('RGB').resize((w,h)); ImageDraw.Draw(im).text((4,4),p[-7:-4]+' s',fill='red'); o.paste(im,(i%c*w,i//c*h))
o.save(S+'back-%s.png'%sys.argv[1]); print(len(f),'moments')
P
