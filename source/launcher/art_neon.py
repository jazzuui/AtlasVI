"""art_neon.py: the launcher's second look: a warm night by the sea, our own art deco hotels with neon and a wet street (neon.jpg, logo_neon.png). Nothing comes from the game."""
from PIL import Image, ImageDraw, ImageFilter, ImageFont, ImageChops
import math, random
S = 2; W, H = 1080 * S, 660 * S; R = random.Random(21); t = open('art.py', encoding='utf-8').read(); exec(t[t.index('def ramp'):t.index('hz = int')]); exec(t[t.index('def palm'):t.index('big = Image.new')])
CY, PK, VI, YE, OR = (60, 236, 232), (255, 70, 164), (164, 96, 255), (255, 224, 120), (255, 140, 96)
gy = int(H * .735) # where the street begins
im = Image.new('RGB', (W, H)); im.paste(ramp([(0, (4, 10, 34)), (.38, (10, 34, 74)), (.68, (30, 74, 118)), (.88, (118, 62, 138)), (1, (214, 84, 146))], W, gy), (0, 0))
d = ImageDraw.Draw(im)
for i in range(260): x, y, b = R.randrange(W), int(gy * .62 * R.random() ** 1.4), R.randrange(90, 230); r = R.choice([.6, .8, 1.1, 1.6]); d.ellipse((x - r, y - r, x + r, y + r), fill=(b, b, min(255, b + 25)))
mx, my, mr = int(W * .335), int(H * .20), 40 * S; g = Image.new('L', (W, H)); ImageDraw.Draw(g).ellipse((mx - mr * 2.2, my - mr * 2.2, mx + mr * 2.2, my + mr * 2.2), fill=110); im = Image.composite(ImageChops.screen(im, Image.new('RGB', (W, H), (110, 170, 200))), im, g.filter(ImageFilter.GaussianBlur(38 * S)))
m = Image.new('L', (W, H)); ImageDraw.Draw(m).ellipse((mx - mr, my - mr, mx + mr, my + mr), fill=255); moon = Image.new('RGB', (W, H), (236, 240, 232)); dm = ImageDraw.Draw(moon)
for x, y, r in ((-14, -10, 9), (10, -16, 6), (14, 8, 11), (-8, 14, 7), (-22, 6, 4)): dm.ellipse((mx + (x - r) * S, my + (y - r) * S, mx + (x + r) * S, my + (y + r) * S), fill=(208, 218, 218))
im.paste(moon.filter(ImageFilter.GaussianBlur(2 * S)), (0, 0), m.filter(ImageFilter.GaussianBlur(1.4)))
c = Image.new('L', (W, H)); d = ImageDraw.Draw(c)
for i in range(46):
    y = int(gy * (.18 + .62 * R.random())); x = R.randrange(-300, W); l = R.randrange(200, 900); q = R.randrange(4, 14)
    for k in range(6): d.ellipse((x + k * l // 7, y - q, x + k * l // 7 + l // 3, y + q), fill=R.randrange(30, 74))
im = Image.composite(ImageChops.screen(im, Image.new('RGB', (W, H), (150, 90, 170))), im, c.filter(ImageFilter.GaussianBlur(9 * S)))
wall = Image.new('RGBA', (W, H)); w = ImageDraw.Draw(wall); neon = Image.new('RGB', (W, H)); n = ImageDraw.Draw(neon) # houses, and by itself every light
far = Image.new('RGBA', (W, H)); f = ImageDraw.Draw(far); x = 0
while x < W: # towers behind the hotels
    q = R.randrange(26, 60) * S; h = int((150 + 210 * R.random() * (.55 + .45 * math.sin(x / W * 7 + 1) ** 2)) * S); f.rectangle((x, gy - h, x + q, gy), fill=(16, 26, 62, 255))
    for wy in range(gy - h + 8 * S, gy, 9 * S):
        for wx in range(x + 5 * S, x + q - 5 * S, 8 * S):
            if R.random() < .16: f.rectangle((wx, wy, wx + 3 * S, wy + 3 * S), fill=R.choice([(255, 214, 150, 150), (120, 226, 230, 130), (255, 140, 190, 130)]))
    x += q + R.randrange(4, 26) * S
im.paste(far, (0, 0), far.filter(ImageFilter.GaussianBlur(1.2)))
def tube(pts, col, k=2.4): n.line(pts, fill=col, width=int(k * S), joint='curve')
F = r'C:\Windows\Fonts\bahnschrift.ttf'
def hotel(x, wd, fl, base, a, b, name, kind):
    fh = 40 * S; top = gy - fl * fh - 46 * S; x1 = x + wd; dark = tuple(int(v * .62) for v in base); w.rectangle((x, top, x1, gy), fill=base + (255,)); mid = (x + x1) // 2; bw = int(wd * .17)
    for i in range(3): s = i * 9 * S; w.rectangle((mid - bw + s // 2, top - (26 + 16 * i) * S, mid + bw - s // 2, top), fill=tuple(min(255, int(v * (1.10 + .08 * i))) for v in base) + (255,)) # the stepped crown
    w.rectangle((mid - bw, top, mid + bw, gy), fill=tuple(min(255, int(v * 1.14)) for v in base) + (255,))
    for i in range(fl):
        y = top + 12 * S + i * fh
        for sd in (0, 1):
            l, r = (x + 9 * S, mid - bw - 9 * S) if sd == 0 else (mid + bw + 9 * S, x1 - 9 * S); k = max(1, (r - l) // (30 * S)); u = (r - l) / k
            for j in range(k):
                lit = R.random(); col = (255, 206, 138) if lit < .34 else (255, 150, 178) if lit < .42 else (112, 214, 222) if lit < .50 else (24, 34, 66); box = (l + j * u + 4 * S, y, l + (j + 1) * u - 4 * S, y + 19 * S); w.rounded_rectangle(box, 3 * S, fill=col + (255,)); w.line(((box[0] + box[2]) / 2, y, (box[0] + box[2]) / 2, y + 19 * S), fill=dark + (255,), width=S)
                if lit < .5: n.rounded_rectangle(box, 3 * S, fill=tuple(v // 5 for v in col))
            w.rectangle((l - 6 * S, y - 7 * S, r + 6 * S, y - 3 * S), fill=tuple(min(255, int(v * 1.35)) for v in base) + (255,)) # the "eyebrow" over the windows
            if kind != 1 or i % 2 == 0: tube([(l - 6 * S, y - 3 * S), (r + 6 * S, y - 3 * S)], a, 1.5)
    tube([(x + 2 * S, gy - 40 * S), (x + 2 * S, top + 2 * S), (mid - bw, top + 2 * S)], b); tube([(mid + bw, top + 2 * S), (x1 - 2 * S, top + 2 * S), (x1 - 2 * S, gy - 40 * S)], b)
    p = [(mid - bw, top)]; 
    for i in range(3): s = i * 9 * S // 2; p += [(mid - bw + s, top - (26 + 16 * (i - 1)) * S if i else top), (mid - bw + s, top - (26 + 16 * i) * S)]
    tube(p + [(2 * mid - q0, q1) for q0, q1 in reversed(p)], a)
    if kind == 2:
        for i in (-1, 0, 1): tube([(mid + i * bw * .5, top - 10 * S), (mid + i * bw * .5, gy - 60 * S)], a if i else b, 2)
    else: # the name, letter under letter
        ft = ImageFont.truetype(F, 27 * S); ft.set_variation_by_name(b'Bold Condensed'); st = min(29 * S, (gy - 70 * S - top) / max(1, len(name)))
        for i, ch in enumerate(name): n.text((mid - ft.getlength(ch) / 2, top + 2 * S + i * st), ch, font=ft, fill=b)
    w.rectangle((x - 4 * S, gy - 42 * S, x1 + 4 * S, gy - 35 * S), fill=tuple(min(255, int(v * 1.5)) for v in base) + (255,)); tube([(x - 4 * S, gy - 35 * S), (x1 + 4 * S, gy - 35 * S)], b, 2.6); w.rectangle((x + 8 * S, gy - 33 * S, x1 - 8 * S, gy), fill=(206, 142, 98, 255)); n.rectangle((x + 8 * S, gy - 33 * S, x1 - 8 * S, gy), fill=(64, 38, 24))
    for i in range(1, 9): q = x + 8 * S + (wd - 16 * S) * i // 9; w.rectangle((q - 2 * S, gy - 33 * S, q + 2 * S, gy), fill=dark + (255,))
x = -30 * S
for wd, fl, base, a, b, nm, k in ((176, 5, (54, 92, 128), CY, PK, 'LAGOON', 0), (138, 4, (124, 62, 104), PK, YE, 'CORAL', 1), (166, 6, (58, 66, 124), VI, CY, '', 2), (152, 4, (46, 104, 116), CY, OR, 'PALMA', 0), (180, 5, (118, 58, 92), PK, CY, 'SANDBAR', 1), (150, 6, (60, 60, 116), YE, PK, '', 2), (190, 4, (50, 96, 120), CY, PK, 'TIDE', 0)): hotel(x, wd * S, fl, base, a, b, nm, k); x += (wd + 7) * S
sh = Image.new('RGBA', (W, H)); sh.paste(ramp([(0, (6, 10, 34)), (1, (6, 10, 34))], W, H), (0, 0)); sh.putalpha(ImageChops.multiply(wall.split()[3], Image.new('L', (W, H), 70))); im.paste(wall, (0, 0), wall); im.paste(sh, (0, 0), sh)
def light(img, lamps): # tubes with their glow
    o = img
    for r, k in ((30 * S, 1.5), (11 * S, 1.25), (3 * S, 1.0)): o = ImageChops.screen(o, lamps.filter(ImageFilter.GaussianBlur(r)).point(lambda v, k=k: min(255, int(v * k))))
    o = ImageChops.screen(o, lamps); return ImageChops.screen(o, lamps.filter(ImageFilter.GaussianBlur(.6 * S)).point(lambda v: v // 3))
im = light(im, neon)
im.paste(ramp([(0, (30, 26, 66)), (.25, (12, 16, 44)), (1, (4, 8, 26))], W, H - gy), (0, gy)); d = ImageDraw.Draw(im); d.rectangle((0, gy, W, gy + 7 * S), fill=(92, 74, 116)); d.rectangle((0, gy + 7 * S, W, gy + 9 * S), fill=(18, 16, 44))
fl = im.crop((0, gy - (H - gy) * 2, W, gy)).transpose(Image.FLIP_TOP_BOTTOM).resize((W, H - gy - 9 * S)); a = fl.resize((W, 60)).resize(fl.size, Image.BICUBIC).filter(ImageFilter.GaussianBlur(4 * S)); o = Image.new('RGB', a.size); y = 0 # the wet street
while y < a.height: k = R.randrange(1, 5) * S; o.paste(a.crop((0, y, W, y + k)), (int(R.gauss(0, 1) * (2 + 9 * y / a.height) * S), y)); y += k
mk = ramp([(0, (205, 205, 205)), (.5, (150, 150, 150)), (1, (70, 70, 70))], W, a.height).convert('L'); road = im.crop((0, gy + 9 * S, W, H)); im.paste(Image.composite(ImageChops.screen(road, o.filter(ImageFilter.GaussianBlur((1.2 * S)))), road, mk), (0, gy + 9 * S))
d = ImageDraw.Draw(im)
for i in range(9): x = (i * 150 - 40) * S; y = gy + 92 * S; d.polygon([(x, y), (x + 78 * S, y), (x + 70 * S, y + 6 * S), (x - 10 * S, y + 6 * S)], fill=(196, 176, 150))
big = Image.new('RGBA', (W, H)); d = ImageDraw.Draw(big); ink = (5, 10, 28, 255)
for a in ((W - 26 * S, H + 10 * S, 610 * S, -.07, 3), (16 * S, H - 6 * S, 420 * S, .13, 9), (W * .425, gy + 14 * S, 235 * S, .05, 5)): palm(d, a[0], a[1], a[2], a[3], ink, a[4])
al = big.split()[3]; rim = ImageChops.subtract(al, ImageChops.offset(al, 2 * S, 0)).filter(ImageFilter.GaussianBlur(.8)); im.paste(big, (0, 0), big.filter(ImageFilter.GaussianBlur(.7))); im = Image.composite(ImageChops.screen(im, Image.new('RGB', (W, H), (40, 150, 170))), im, rim.point(lambda v: v * 3 // 5)); im.save('neon.jpg', quality=92)
f = ImageFont.truetype(F, 300); f.set_variation_by_name(b'Bold Condensed'); a, v = f.getlength('ATLAS'), f.getlength('VI'); lw, lh = int(a + v + 190), 370; m = Image.new('L', (lw, lh)); ImageDraw.Draw(m).text((46, 20), 'ATLAS', font=f, fill=255); vi = Image.new('L', (lw, lh)); ImageDraw.Draw(vi).text((90 + a, 20), 'VI', font=f, fill=255)
L = Image.new('RGBA', (lw, lh)); sh = ImageChops.lighter(m, vi).filter(ImageFilter.GaussianBlur(14)).point(lambda q: q * 3 // 4); L.paste((3, 8, 26, 255), (0, 6), sh); gl = Image.new('RGBA', (lw, lh), PK + (0,)); gl.putalpha(vi.filter(ImageFilter.GaussianBlur(18))); L.alpha_composite(gl); L.paste((248, 255, 255, 255), (0, 0), m); L.paste(ramp([(0, (255, 176, 220)), (.5, (255, 84, 172)), (1, (232, 40, 150))], lw, lh).convert('RGBA'), (0, 0), vi); L.crop(L.getbbox()).save('logo_neon.png')
v = im.convert('RGBA'); L = Image.open('logo_neon.png'); L = L.resize((int(L.width * 92 * S / L.height), 92 * S)); v.alpha_composite(L, (40 * S, 30 * S)); v.convert('RGB').resize((1080, 660), Image.LANCZOS).save('look_neon.jpg', quality=93)
