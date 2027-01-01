"""draw_walks.py <walk-*.txt> <out.jpg> <eye x y z> <look x y z> [lens degrees]: a quick look at the squares of roads and sidewalks: far ones first, each in its own colour, joints of the slabs as lines"""
import sys, math
from PIL import Image, ImageDraw
f, out = sys.argv[1:3]; v = [float(a) for a in sys.argv[3:10]]; eye, look = v[:3], v[3:6]; lens = v[6] if len(v) > 6 else 55
W, H = 1400, 800; d = [look[i] - eye[i] for i in range(3)]; n = math.sqrt(sum(c * c for c in d)); d = [c / n for c in d]
r = [d[1], -d[0], 0]; m = math.hypot(r[0], r[1]); r = [c / m for c in r]; u = [r[1] * d[2] - r[2] * d[1], r[2] * d[0] - r[0] * d[2], r[0] * d[1] - r[1] * d[0]]; k = W / 2 / math.tan(math.radians(lens) / 2)
def cam(p): q = [p[i] - eye[i] for i in range(3)]; return sum(q[i] * r[i] for i in range(3)), sum(q[i] * u[i] for i in range(3)), sum(q[i] * d[i] for i in range(3))
def scr(c): return W / 2 + c[0] / c[2] * k, H / 2 - c[1] / c[2] * k
def clip(l):
    o = []
    for i in range(len(l)):
        a, b = l[i], l[(i + 1) % len(l)]
        if a[2] > .2: o.append(a)
        if (a[2] > .2) != (b[2] > .2): t = (.2 - a[2]) / (b[2] - a[2]); o.append(tuple(a[j] + (b[j] - a[j]) * t for j in range(3)))
    return o
q = []
for line in open(f):
    w = line.split(); p = [[float(w[i * 3 + j]) for j in range(3)] for i in range(4)]; tint, paint = int(w[12]), int(w[13]); uv = [[float(w[14 + i * 2 + j]) for j in range(2)] for i in range(4)]; c = [cam(a) for a in p]
    if max(a[2] for a in c) < .3: continue
    q.append((max(a[2] for a in c) if False else sum(a[2] for a in c) / 4, p, tint, paint, uv, c))
q.sort(key=lambda a: -a[0]); im = Image.new('RGB', (W, H), (120, 165, 90)); g = ImageDraw.Draw(im)
for _, p, tint, paint, uv, c in q:
    a = [p[1][i] - p[0][i] for i in range(3)]; b = [p[3][i] - p[0][i] for i in range(3)]; b2 = [p[2][i] - p[0][i] for i in range(3)]; b = b if sum(abs(x) for x in b) > 1e-3 else b2; nn = [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]]; ln = math.sqrt(sum(x * x for x in nn)) or 1; nz = abs(nn[2]) / ln; side = (nn[0] * .5 + nn[1] * .3) / ln
    wall = paint == 0xFF000000; base = (tint & 255, tint >> 8 & 255, tint >> 16 & 255); s = (.62 + .38 * nz + .12 * abs(side)) * (.86 if wall else .33 if paint != 0xFFFF0000 or max(base) - min(base) < 30 and max(base) < 200 else 1); col = tuple(min(255, int(x * s)) for x in base); l = clip(c)
    if len(l) < 3: continue
    s2 = [scr(a) for a in l]; g.polygon(s2, fill=col)
    if wall and nz > .5: # the joints: where a picture begins anew
        for ax in (0, 1):
            t0, t1 = uv[0][ax], uv[1][ax]; t2, t3 = uv[3][ax], uv[2][ax]
            for e0, e1, f0, f1, A, B, C_, D in (((t0, t1, t2, t3, p[0], p[1], p[3], p[2])),):
                if abs(e1 - e0) > 1e-6:
                    for i in range(math.ceil(min(e0, e1)), math.floor(max(e0, e1)) + 1):
                        h = (i - e0) / (e1 - e0); h2 = (i - f0) / (f1 - f0) if abs(f1 - f0) > 1e-6 else h; x = cam([A[j] + (B[j] - A[j]) * h for j in range(3)]); y = cam([C_[j] + (D[j] - C_[j]) * h2 for j in range(3)])
                        if x[2] > .3 and y[2] > .3: g.line([scr(x), scr(y)], fill=tuple(int(z * .72) for z in col), width=max(1, int(k * .02 / x[2])))
im.save(out, quality=90); print(len(q), 'squares')
