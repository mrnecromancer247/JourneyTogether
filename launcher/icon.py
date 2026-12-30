# icon.py: draws the launcher's icon: a robed traveller before a red disc (own drawing, nothing is taken from the game)
from PIL import Image, ImageDraw, ImageFilter, ImageChops
S=1024
def grad(a,b): # from top to bottom
    g=Image.linear_gradient('L').resize((S,S)); return Image.composite(Image.new('RGB',(S,S),b),Image.new('RGB',(S,S),a),g)
def mask(f): m=Image.new('L',(S,S)); f(ImageDraw.Draw(m)); return m
def curve(*p): # smooth line through the points (Catmull-Rom)
    p=[p[0],*p,p[-1]]; o=[]
    for a,b,c,d in zip(p,p[1:],p[2:],p[3:]):
        for i in range(24):
            t=i/24; o.append(tuple(.5*(2*b[k]+(c[k]-a[k])*t+(2*a[k]-5*b[k]+4*c[k]-d[k])*t*t+(3*b[k]-a[k]-3*c[k]+d[k])*t**3) for k in(0,1)))
    return o+[p[-1]]
def both(half): return half+[(S-x,y) for x,y in reversed(half)]
im=Image.new('RGBA',(S,S)); disc=mask(lambda d:d.ellipse((40,60,984,1004),fill=255)); im.paste(grad((255,86,62),(176,12,22)),mask=disc)
g=mask(lambda d:d.ellipse((250,120,774,700),fill=150)).filter(ImageFilter.GaussianBlur(110)); im.paste((255,176,120),mask=ImageChops.multiply(g,disc)) # light behind the traveller
robe=both(curve((372,40),(392,150),(372,330),(330,520),(262,720),(206,900))+curve((206,900),(222,948),(330,990),(512,1004))); body=mask(lambda d:d.polygon(robe,fill=255))
sh=body.filter(ImageFilter.GaussianBlur(26)); im.paste((70,0,8),mask=ImageChops.multiply(sh,disc).point(lambda v:v*6//10)); im.paste(grad((150,14,20),(74,4,14)),mask=body)
f=mask(lambda d:[d.polygon(curve((512,560),(470,700),(440,860),(430,1000))+[(500,1000)],fill=90),d.polygon(curve((640,480),(690,680),(740,860),(770,960))+[(700,980)],fill=80)]).filter(ImageFilter.GaussianBlur(20)); im.paste((214,44,38),mask=ImageChops.multiply(f,body)) # folds
def band(y,h,dip,c):
    up=curve((150,y),(512,y+dip),(874,y)); m=mask(lambda d:d.polygon(up+[(x,q+h) for x,q in reversed(up)],fill=255)); im.paste(c,mask=ImageChops.multiply(m,body))
band(842,26,62,(244,184,84)); band(890,12,62,(244,184,84))
band(150,34,20,(244,184,84)) # edge of the hood
face=mask(lambda d:d.polygon(both(curve((398,232),(402,330),(440,430),(512,500))),fill=255)); im.paste((34,6,10),mask=face)
for x in(452,572): im.paste((255,250,232),mask=mask(lambda d:d.ellipse((x-30,292,x+30,340),fill=255)))
if __name__=='__main__':
    im.save('build/icon.ico',sizes=[(n,n) for n in (16,20,24,32,40,48,64,96,128,256)]); im.resize((256,256),Image.LANCZOS).save('build/icon.png')
