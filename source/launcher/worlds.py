# worlds.py: draws the pictures of the page "Choose where to build" (our own drawing, nothing of the game): world_sea.jpg, world_leonida.jpg and their small ones
import math, os, random
from PIL import Image, ImageDraw
HERE = os.path.dirname(os.path.abspath(__file__))
def cover(w,h,isle):
    q=3; im=Image.new('RGB',(w*q,h*q)); d=ImageDraw.Draw(im); H=h*q; W=w*q; hor=int(H*.46)
    for y in range(H):
        if y<hor: t=y/hor; c=[int(a+(b-a)*t) for a,b in zip((66,150,205),(190,228,232))]
        else: t=(y-hor)/(H-hor); c=[int(a+(b-a)*t) for a,b in zip((44,170,184),(14,74,122))]
        d.line([(0,y),(W,y)],fill=tuple(c))
    d.ellipse([W*.74,H*.09,W*.74+H*.15,H*.24],fill=(255,240,200))
    r=random.Random(4)
    for i in range(70):
        y=hor+4+(H-hor)*r.random()**1.5; x=r.random()*W; l=(y-hor)*.35+10; d.line([(x,y),(x+l,y)],fill=(120,214,214) if y<H*.7 else (44,124,164),width=q)
    if isle:
        def hill(x0,x1,top,c):
            p=[(x0+(x1-x0)*i/60, hor+q-(hor-top)*math.sin(math.pi*i/60)**1.3) for i in range(61)]; d.polygon(p,fill=c)
        for x,bw,bh in ((.06,.035,.2),(.1,.03,.28),(.137,.04,.16),(.185,.03,.24),(.222,.04,.13)): d.rectangle([W*x,hor-H*bh,W*(x+bw),hor],fill=(126,176,190))
        hill(-W*.05,W*.42,hor-H*.07,(70,140,118)); hill(W*.3,W*1.1,hor-H*.12,(52,120,96))
        d.polygon([(0,H),(0,H*.80),(W*.2,H*.70),(W*.52,H*.72),(W*.82,H*.88),(W*.9,H)],fill=(238,214,164)); d.polygon([(0,H),(0,H*.90),(W*.2,H*.81),(W*.45,H*.86),(W*.6,H)],fill=(64,142,84))
        def palm(x,y,s,lean):
            pts=[(x+lean*(i/20)**2,y-s*i/20) for i in range(21)]; d.line(pts,fill=(98,72,52),width=int(s*.055),joint='curve'); tx,ty=pts[-1]
            for a in (-165,-135,-100,-70,-35,-8,20,160,200):
                a=math.radians(a); L=s*.46; up=[]; lo=[]
                for i in range(13):
                    t=i/12; px=tx+math.cos(a)*L*t; py=ty+math.sin(a)*L*t+L*.55*t*t; wv=s*.055*math.sin(math.pi*min(1,t*.93+.07)); up.append((px,py-wv)); lo.append((px,py+wv*.5))
                d.polygon(up+lo[::-1],fill=(34,104,68))
        palm(W*.24,H*.84,H*.56,W*.05); palm(W*.38,H*.82,H*.42,-W*.035)
    return im.resize((w,h),Image.LANCZOS)
for name, isle in (('sea', 0), ('leonida', 1)):
    cover(1300, 818, isle).save(os.path.join(HERE, 'world_%s.jpg' % name), quality=90)
    cover(1308, 360, isle).save(os.path.join(HERE, 'world_%s_wide.jpg' % name), quality=90)
    cover(252, 162, isle).save(os.path.join(HERE, 'world_%s_small.jpg' % name), quality=92)
