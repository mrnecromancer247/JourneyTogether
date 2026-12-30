#!/bin/sh
# zoom.sh <name>: close-up of the travellers in all four views -> runtime/shots/<name>.png
cd /d/DEV/JourneyTogether/mod/tests; sh views.sh; cd ../../runtime/shots; python -c "
from PIL import Image
o=Image.new('RGB',(1300,740))
for i in range(4):
    im=Image.open('shot%d.png'%(i+1)); w,h=im.size; c=im.crop((int(w*.18),int(h*.42),int(w*.60),int(h*.86))).resize((650,370)); o.paste(c,((i%2)*650,(i//2)*370))
o.save('$1.png')"
