"""shotgrid.py <name> <l> <t> <r> <b>: the same cut (0..1) of shot1..4 side by side, enlarged -> runtime/shots/<name>.png"""
import sys; from PIL import Image
S='D:/DEV/JourneyTogether/runtime/shots/'; b=[float(x) for x in sys.argv[2:6]]; o=Image.new('RGB',(1600,900))
for i in range(4):
    im=Image.open(S+'shot%d.png'%(i+1)); w,h=im.size; o.paste(im.crop((int(w*b[0]),int(h*b[1]),int(w*b[2]),int(h*b[3]))).resize((800,450)),(i%2*800,i//2*450))
o.save(S+sys.argv[1]+'.png')
