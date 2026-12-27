"""art.py: draws the launcher's own sunset (sky.jpg), its logo (logo.png) and its icon (atlas.ico). Everything is drawn here; nothing comes from the game."""
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
import math, random
S = 2; W, H = 1080 * S, 660 * S; R = random.Random(6)
def ramp(stops, w, h):
    c = Image.new('RGB', (1, h)); p = c.load()
    for y in range(h):
        t = y / (h - 1); k = max(i for i in range(len(stops)) if stops[i][0] <= t); k = min(k, len(stops) - 2); a, b = stops[k], stops[k + 1]; u = (t - a[0]) / (b[0] - a[0]); p[0, y] = tuple(round(a[1][i] + (b[1][i] - a[1][i]) * u) for i in range(3))
    return c.resize((w, h))
hz = int(H * .60)
im = Image.new('RGB', (W, H)); im.paste(ramp([(0, (30, 14, 66)), (.30, (92, 28, 112)), (.56, (196, 48, 128)), (.78, (255, 104, 122)), (.93, (255, 164, 104)), (1, (255, 214, 140))], W, hz), (0, 0)); im.paste(ramp([(0, (236, 112, 122)), (.12, (166, 58, 126)), (.45, (74, 28, 98)), (1, (22, 12, 48))], W, H - hz), (0, hz))
def glow(x, y, r, c, blur, a=255):
    m = Image.new('L', (W, H)); ImageDraw.Draw(m).ellipse((x - r, y - r, x + r, y + r), fill=a); return m.filter(ImageFilter.GaussianBlur(blur)), Image.new('RGB', (W, H), c)
sx, sy = int(W * .63), hz - 70 * S
for r, c, b, a in ((330 * S, (255, 120, 120), 110 * S, 120), (190 * S, (255, 190, 130), 60 * S, 150)): m, c = glow(sx, sy, r, c, b, a); im = Image.composite(ImageChops.screen(im, c), im, m)
sun = Image.new('L', (W, H)); ImageDraw.Draw(sun).ellipse((sx - 96 * S, sy - 96 * S, sx + 96 * S, sy + 96 * S), fill=255); sun.paste(0, (0, hz, W, H)); im.paste(ramp([(0, (255, 244, 196)), (1, (255, 176, 104))], W, H), (0, 0), sun.filter(ImageFilter.GaussianBlur(1.5)))
c = Image.new('L', (W, H)); d = ImageDraw.Draw(c) # long thin evening clouds
for i in range(120):
    y = int(hz * (.10 + .80 * R.random() ** .8)); x = R.randrange(-200, W); l = R.randrange(120, 760) * S // 2; t = R.randrange(2, 9) * S // 2
    for k in range(6): o = R.randrange(-3, 4) * S; d.ellipse((x + k * l // 7, y - t + o, x + k * l // 7 + l // 3, y + t + o), fill=R.randrange(50, 120))
c = c.filter(ImageFilter.GaussianBlur(5 * S)); im = Image.composite(ImageChops.screen(im, Image.new('RGB', (W, H), (255, 120, 150))), im, c)
sk = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(sk); x = 0 # the skyline, far away
while x < W:
    w = R.randrange(14, 40) * S; f = math.exp(-((x / W - .30) / .16) ** 2) + .65 * math.exp(-((x / W - .90) / .09) ** 2); h = int((10 + 118 * f * R.uniform(.45, 1)) * S)
    if f > .06:
        d.rectangle((x, hz - h, x + w, hz), fill=(86, 30, 98, 255)); 
        if h > 80 * S and R.random() < .5: d.rectangle((x + w // 2 - 1, hz - h - 16 * S, x + w // 2 + 1, hz - h), fill=(86, 30, 98, 255))
        for wy in range(hz - h + 6 * S, hz - 6 * S, 7 * S):
            for wx in range(x + 4 * S, x + w - 4 * S, 6 * S):
                if R.random() < .33: d.rectangle((wx, wy, wx + 2 * S, wy + 3 * S), fill=R.choice([(255, 214, 140, 210), (255, 150, 170, 190), (140, 235, 235, 170)]))
    x += w + R.randrange(0, 6) * S
im.paste(sk, (0, 0), sk.filter(ImageFilter.GaussianBlur(.8)))
fl = sk.crop((0, hz - 140 * S, W, hz)).transpose(Image.FLIP_TOP_BOTTOM).filter(ImageFilter.GaussianBlur(4 * S)); fl.putalpha(fl.split()[3].point(lambda v: v * 5 // 12)); im.paste(fl, (0, hz), fl)
s = Image.new('L', (W, H)); d = ImageDraw.Draw(s) # the sun's road over the sea, and small waves
for i in range(900):
    t = R.random() ** 1.5; y = hz + int(t * (H - hz)); spread = (50 + 260 * t) * S; x = sx + R.gauss(0, 1) * spread * .5; l = (6 + 46 * t) * S * R.uniform(.4, 1.4); d.ellipse((x - l, y - (1 + 2 * t) * S * .7, x + l, y + (1 + 2 * t) * S * .7), fill=int(235 * (1 - t * .72)))
for i in range(700): t = R.random(); y = hz + int(t * (H - hz)); x = R.randrange(W); l = (5 + 40 * t) * S; d.ellipse((x - l, y - S * .6, x + l, y + S * .6), fill=36)
im = Image.composite(ImageChops.screen(im, Image.new('RGB', (W, H), (255, 176, 128))), im, s.filter(ImageFilter.GaussianBlur(1.6)))
def palm(d, x, y, h, lean, col, seed): # one palm: a bent trunk and hanging leaves
    q = random.Random(seed); pts = [(x + lean * h * (t * t), y - h * t) for t in (i / 24 for i in range(25))]
    for i in range(24): a, b = pts[i], pts[i + 1]; w = h * (.028 - .013 * i / 24); d.polygon([(a[0] - w, a[1]), (a[0] + w, a[1]), (b[0] + w, b[1]), (b[0] - w, b[1])], fill=col)
    tx, ty = pts[-1]
    for k in range(11):
        ang = math.pi * (k / 10) * 1.16 - math.pi * .08 + q.uniform(-.07, .07); L = h * q.uniform(.34, .44) * (1 - .18 * math.sin(max(0, min(math.pi, ang)))); n = 30; line = []
        for i in range(n + 1): t = i / n; line.append((tx - math.cos(ang) * L * t, ty - math.sin(ang) * L * t * 1.02 + L * (.40 + .34 * abs(math.cos(ang))) * t ** 2.3))
        for i in range(n):
            a, b = line[i], line[i + 1]; t = i / n; w = h * .010 * (1 - t) + 1; d.line((a, b), fill=col, width=max(1, int(w))); g = h * .078 * math.sin(math.pi * min(1, t * 1.02 + .06)) ** .7
            dx, dy = b[0] - a[0], b[1] - a[1]; m = math.hypot(dx, dy) or 1; dx /= m; dy /= m
            for sgn in (-1, 1): ex, ey = a[0] + dx * g * .75 - dy * g * sgn * .55, a[1] + dy * g * .75 + dx * g * sgn * .55 + g * .30; d.polygon([a, b, (ex, ey)], fill=col)
    for k in range(4): r = h * .018; ox, oy = tx + q.uniform(-1, 1) * h * .03, ty + h * .025; d.ellipse((ox - r, oy - r, ox + r, oy + r), fill=col)
big = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(big); ink = (26, 10, 44, 255)
d.polygon([(0, H), (0, H - 60 * S)] + [(x, H - (60 - 66 * (x / (W * .34)) ** 1.4 + 4 * math.sin(x / 90)) * S) for x in range(0, int(W * .34), 20)] + [(int(W * .34), H)], fill=ink); d.polygon([(W, H), (W, H - 92 * S)] + [(x, H - (92 * ((x - W * .72) / (W * .28)) ** 1.3 + 3 * math.sin(x / 70)) * S) for x in range(W, int(W * .72), -20)] + [(int(W * .72), H)], fill=ink)
for a in ((W - 70 * S, H - 60 * S, 500 * S, -.14, 3), (W - 170 * S, H - 40 * S, 350 * S, -.10, 5), (30 * S, H - 40 * S, 330 * S, .16, 9)): palm(d, a[0], a[1], a[2], a[3], ink, a[4])
im.paste(big, (0, 0), big.filter(ImageFilter.GaussianBlur(.7)))
b = Image.new('L', (W, H)); d = ImageDraw.Draw(b) # a few gulls
for i in range(7):
    x, y, r = W * .50 + R.uniform(-1, 1) * 170 * S, H * .15 + R.uniform(-1, 1) * 34 * S, R.uniform(5, 10) * S; d.line([(x - r, y - r * .35), (x - r * .4, y - r * .5), (x, y), (x + r * .4, y - r * .5), (x + r, y - r * .3)], fill=210, width=int(1.4 * S), joint='curve')
im.paste((40, 14, 66), (0, 0), b.filter(ImageFilter.GaussianBlur(.6))); im.save('sky.jpg', quality=92)
F = r'C:\Windows\Fonts\bahnschrift.ttf'; f = ImageFont.truetype(F, 300); f.set_variation_by_name(b'Bold Condensed') # the logo
def wide(t): return f.getlength(t)
a, v = wide('ATLAS'), wide('VI'); lw, lh = int(a + v + 150), 330; logo = Image.new('RGBA', (lw, lh)); m = Image.new('L', (lw, lh)); ImageDraw.Draw(m).text((30, 0), 'ATLAS', font=f, fill=255); vi = Image.new('L', (lw, lh)); ImageDraw.Draw(vi).text((30 + a + 44, 0), 'VI', font=f, fill=255)
sh = ImageChops.lighter(m, vi).filter(ImageFilter.GaussianBlur(14)).point(lambda q: q * 3 // 4); logo.paste((20, 6, 40, 255), (0, 6), sh); logo.paste((255, 250, 244, 255), (0, 0), m)
face = ramp([(0, (255, 214, 120)), (.30, (255, 150, 90)), (.62, (255, 74, 146)), (1, (150, 60, 220))], lw, lh).convert('RGBA'); logo.paste(face, (0, 0), vi); logo.crop(logo.getbbox()).save('logo.png')
n = 512; ic = im.crop((int(sx - 330 * S), int(hz - 250 * S), int(sx + 90 * S), int(hz + 170 * S))).resize((n, n)).convert('RGBA'); g = ImageFont.truetype(F, 380); g.set_variation_by_name(b'Bold Condensed'); d = ImageDraw.Draw(ic); w = g.getlength('VI'); d.text(((n - w) / 2 + 7, 46), 'VI', font=g, fill=(40, 10, 60, 160)); d.text(((n - w) / 2, 38), 'VI', font=g, fill=(255, 250, 244, 255)); k = Image.new('L', (n, n)); ImageDraw.Draw(k).rounded_rectangle((8, 8, n - 8, n - 8), 110, fill=255); ic.putalpha(k); ic.save('atlas.ico', sizes=[(16, 16), (24, 24), (32, 32), (48, 48), (64, 64), (128, 128), (256, 256)])
v = im.convert('RGBA'); L = Image.open('logo.png'); L = L.resize((int(L.width * 92 * S / L.height), 92 * S)); v.alpha_composite(L, (44 * S, 34 * S)); v.alpha_composite(ic.resize((180, 180)), (W // 2, 60)); v.convert('RGB').resize((1080, 660)).save('look.jpg', quality=92)
