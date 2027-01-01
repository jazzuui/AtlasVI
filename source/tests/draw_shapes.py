"""draw_shapes.py <shapes.txt> <out.jpg> [picture behind] [folder with pictures.pic]: draws the editor's shapes, about as the overlay does"""
import io, os, struct, sys
from PIL import Image, ImageDraw, ImageFont
W, H = 2560, 1440; L = open(sys.argv[1], encoding='utf-8').read().split('\n')
if L[0].startswith('s\t'): W, H = (int(float(v)) for v in L.pop(0).split('\t')[1:3])
back = sys.argv[3] if len(sys.argv) > 3 and os.path.exists(sys.argv[3]) else None; I = Image.open(back).convert('RGB').resize((W, H)) if back else Image.new('RGB', (W, H), (90, 130, 70))
P = {}; pack = os.path.join(sys.argv[4], 'pictures.pic') if len(sys.argv) > 4 else ''
if os.path.exists(pack):
    f = open(pack, 'rb'); n = struct.unpack('<4sI', f.read(8))[1]; t = f.read(24 * n)
    for i in range(n): m, at, size, _ = struct.unpack_from('<QQII', t, i * 24); P['%016X' % m] = (at, size)
F = {0: 'segoeui.ttf', 1: 'seguisb.ttf', 2: 'segoeuib.ttf'}; fonts = {}; Z = 3; clip = None
def put(x0, y0, x1, y1, paint): # paint on a small enlarged piece, then lay it over the picture: smooth edges
    a, b, c, d = int(x0) - 2, int(y0) - 2, int(x1) + 3, int(y1) + 3
    if clip: a, b, c, d = max(a, clip[0]), max(b, clip[1]), min(c, clip[2]), min(d, clip[3])
    a, b, c, d = max(a, 0), max(b, 0), min(c, W), min(d, H)
    if c <= a or d <= b: return
    big = (c - a) * (d - b) > 700000; z = 1 if big else Z; M = Image.new('L', ((c - a) * z, (d - b) * z), 0); alpha, col = paint(ImageDraw.Draw(M), lambda x, y: ((x - a) * z, (y - b) * z), z); M = M if z == 1 else M.resize((c - a, d - b), Image.BOX); I.paste(col, (a, b, c, d), M.point(lambda v: int(v * alpha)))
for l in L:
    if not l: continue
    q = l.split('\t'); a, b, c, d, rnd, th, r, g, bl, al = map(float, q[1:11]); col = tuple(max(0, min(255, int(255 * v))) for v in (r, g, bl)); k = q[0]
    if k == 'c': clip = (round(a), round(b), round(a + c), round(b + d))
    elif k == 'C': clip = None
    elif k == 'r' and c > 0 and d > 0: put(a, b, a + c, b + d, lambda D, t, z: (D.rounded_rectangle([*t(a, b), max(t(a, b)[0], t(a + c, b + d)[0] - 1), max(t(a, b)[1], t(a + c, b + d)[1] - 1)], min(rnd, c / 2, d / 2) * z, fill=255), (al, col))[1])
    elif k == 'o' and c > 0 and d > 0: put(a - th, b - th, a + c + th, b + d + th, lambda D, t, z: (D.rounded_rectangle([*t(a - th / 2, b - th / 2), *t(a + c + th / 2, b + d + th / 2)], (min(rnd, c / 2, d / 2) + th / 2) * z, outline=255, width=max(1, round(th * z))), (al, col))[1])
    elif k == 'm': # the see-through map of the page Water: its picture lies beside the scene
        z = open(os.path.splitext(sys.argv[1])[0] + '.sea', 'rb').read(); w_, h_ = struct.unpack_from('<2i', z); m_ = Image.frombytes('RGBA', (w_, h_), z[8:]).resize((round(c), round(d)), Image.BILINEAR); I.paste(m_.convert('RGB'), (round(a), round(b)), m_.getchannel('A'))
    elif k == 'l': put(min(a, c) - th, min(b, d) - th, max(a, c) + th, max(b, d) + th, lambda D, t, z: (D.line([*t(a, b), *t(c, d)], fill=255, width=max(1, round(th * z))), (al, col))[1])
    elif k == 'k' and c > 0:
        if 'K' not in globals():
            K = {}; big = open(os.path.join(sys.argv[4], 'photos.pic'), 'rb'); n = struct.unpack('<4sI', big.read(8))[1]; t = big.read(24 * n)
            for i in range(n): m, at, size = struct.unpack_from('<QQQ', t, i * 24); K['%016X' % m] = (at, size)
        if K.get(q[13], (0, 0))[1]: big.seek(K[q[13]][0]); I.paste(Image.open(io.BytesIO(big.read(K[q[13]][1]))).convert('RGB').resize((round(c), round(d)), Image.LANCZOS), (round(a), round(b)))
    elif k == 'p' and q[13] in P:
        at, size = P[q[13]]; f.seek(at); pic = Image.open(io.BytesIO(f.read(size))).convert('RGB').resize((round(c), round(d)), Image.LANCZOS); x, y = round(a), round(b); box = (x, y, x + pic.width, y + pic.height)
        if clip: e = (max(box[0], clip[0]), max(box[1], clip[1]), min(box[2], clip[2]), min(box[3], clip[3])); pic = pic.crop((e[0] - x, e[1] - y, e[2] - x, e[3] - y)) if e[2] > e[0] and e[3] > e[1] else None; x, y = e[0], e[1]
        if pic: I.paste(pic, (x, y))
    elif k == 'i': L_ = Image.open(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', 'launcher', ('atlas.ico', 'atlas_sunset.ico', 'atlas_neon.ico')[int(q[11])])).convert('RGBA').resize((round(c), round(d)), Image.LANCZOS); I.paste(L_, (round(a), round(b)), L_)
    elif k == 't':
        key = (int(q[11]), round(c * 1.0)); fn = fonts.setdefault(key, None) or ImageFont.truetype('C:/Windows/Fonts/' + F[key[0]], key[1]); fonts[key] = fn; w = fn.getlength(q[13]); x = a - w * int(q[12]) / 2
        M = Image.new('L', (int(w) + 8, int(c * 1.7) + 4), 0); ImageDraw.Draw(M).text((2 + x % 1, 0), q[13], font=fn, fill=255); X, Y = int(x) - 2, round(b)
        if clip: e = Image.new('L', M.size, 0); u = (max(0, clip[0] - X), max(0, clip[1] - Y), min(M.width, clip[2] - X), min(M.height, clip[3] - Y)); (u[2] > u[0] and u[3] > u[1]) and e.paste(M.crop(u), u[:2]); M = e
        I.paste(col, (X, Y, X + M.width, Y + M.height), M.point(lambda v: int(v * al)))
I.save(sys.argv[2], quality=92)
