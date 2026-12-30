"""mosaic.py <name>: runtime/shots/<name>.png = the four whole windows from the last views.sh (nothing cut off, unlike all.png)"""
import os, sys
from PIL import Image
S = 'D:/DEV/JourneyTogether/runtime/shots/'; o = Image.new('RGB', (1280, 720))
for i in range(4):
    f = S+'shot%d.png' % (i+1)
    if os.path.exists(f): o.paste(Image.open(f).resize((640, 360)), ((i%2)*640, (i//2)*360))
o.save(S+sys.argv[1]+'.png')
