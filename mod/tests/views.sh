#!/bin/sh
# Picture of all four views: runtime/shots/all.png
cd /d/DEV/JourneyTogether/mod/tests; S='D:/DEV/JourneyTogether/runtime/shots'
rm -f "$(cygpath -u "$S")"/shot[1-4].png "$(cygpath -u "$S")"/all.png
powershell -ExecutionPolicy Bypass -File shot.ps1 -Out "$S" >/dev/null 2>&1
python -c "
from PIL import Image
o=Image.new('RGB',(1300,740))
import os
for i in range(4):
    if not os.path.exists(r'$S/shot%d.png'%(i+1)): continue
    im=Image.open(r'$S/shot%d.png'%(i+1)).crop((155,120,805,490)); o.paste(im,((i%2)*650,(i//2)*370))
o.save(r'$S/all.png')"
