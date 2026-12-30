#!/bin/sh
# Enlarged middle of all four views: runtime/shots/close.png
cd /d/DEV/JourneyTogether/mod/tests; sh views.sh; python -c "
from PIL import Image
S=r'D:/DEV/JourneyTogether/runtime/shots'
o=Image.new('RGB',(1300,740))
for i in range(4):
    c=Image.open(S+r'/shot%d.png'%(i+1)).crop((255,150,775,446)).resize((650,370),3); o.paste(c,((i%2)*650,(i//2)*370))
o.save(S+r'/close.png')"
