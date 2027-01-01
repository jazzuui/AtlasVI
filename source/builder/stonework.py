"""stonework.py: small old stone bridges out of a few numbers. Nothing of a photo, of a game or of another model is in here.

x runs along the way over the bridge, y across, z up. The land at both ends is z = 0, there the way over the bridge begins and ends level.
Every stone is a real one: the ring of wedge stones round each arch, the courses of the walls, the underside of the arch, the parapets, their coping, the pillars. The fine things (grain, chips, moss) are pictures.
A point knows: place, normal, where it lies in the pictures (metres), light (red, green, blue), and how much of each of the four grounds shows: light granite, dark granite, moss, cobblestone."""
import math
import random
import struct

GRANITE, DARK, MOSS, COBBLE = range(4)
FINE, PLAIN, SHELL = range(3)                 # how much of a stone is drawn: near, some way off, far away


def mix(a, b, t):
    return a + (b - a) * t


def ease(a, b, v):
    v = max(0.0, min(1.0, (v - a) / (b - a)))
    return v * v * (3 - 2 * v)


def _lot(i, j, k, s):
    h = (i * 374761393 + j * 668265263 + k * 1274126177 + s * 2246822519 + 77) & 0xFFFFFFFF
    h = ((h ^ h >> 15) * 0x2C1B3C6D) & 0xFFFFFFFF
    h = ((h ^ h >> 12) * 0x297A2D39) & 0xFFFFFFFF
    return ((h ^ h >> 15) >> 8) / 16777216.0


def cloud(x, y, z, s=0):
    """soft noise in space, -1 to 1, one hill about a metre"""
    i, j, k = math.floor(x), math.floor(y), math.floor(z)
    a, b, c = x - i, y - j, z - k
    a, b, c = a * a * (3 - 2 * a), b * b * (3 - 2 * b), c * c * (3 - 2 * c)
    p = [[mix(_lot(i, j + m, k + n, s), _lot(i + 1, j + m, k + n, s), a) for m in (0, 1)] for n in (0, 1)]
    return 2 * mix(mix(p[0][0], p[0][1], b), mix(p[1][0], p[1][1], b), c) - 1


# ---- plane shapes
def area(Q):
    return .5 * sum(Q[i][0] * Q[(i + 1) % len(Q)][1] - Q[(i + 1) % len(Q)][0] * Q[i][1] for i in range(len(Q)))


def middle(Q):
    A = area(Q)
    if abs(A) < 1e-9:
        return sum(q[0] for q in Q) / len(Q), sum(q[1] for q in Q) / len(Q)
    x = y = 0
    for i, p in enumerate(Q):
        q = Q[(i + 1) % len(Q)]
        c = p[0] * q[1] - q[0] * p[1]
        x += (p[0] + q[0]) * c
        y += (p[1] + q[1]) * c
    return x / (6 * A), y / (6 * A)


def cut(P, K):
    """what of the shape P lies inside of K; K bulges outwards everywhere, both run against the clock"""
    for i, a in enumerate(K):
        b = K[(i + 1) % len(K)]
        ex, ey = b[0] - a[0], b[1] - a[1]
        d = [ex * (p[1] - a[1]) - ey * (p[0] - a[0]) for p in P]
        o = []
        for j, p in enumerate(P):
            q, dp, dq = P[(j + 1) % len(P)], d[j], d[(j + 1) % len(P)]
            if dp >= 0:
                o.append(p)
            if (dp >= 0) != (dq >= 0):
                t = dp / (dp - dq)
                o.append((p[0] + (q[0] - p[0]) * t, p[1] + (q[1] - p[1]) * t))
        P = o
        if len(P) < 3:
            return []
    return P


def tidy(Q, least=.03):
    """without double corners and without corners on a straight line"""
    o = []
    for p in Q:
        if not o or math.dist(p, o[-1]) > least:
            o.append(p)
    while len(o) > 2 and math.dist(o[0], o[-1]) <= least:
        o.pop()
    i = 0
    while len(o) > 3 and i < len(o):
        a, b, c = o[i - 1], o[i], o[(i + 1) % len(o)]
        w = (b[0] - a[0]) * (c[1] - b[1]) - (b[1] - a[1]) * (c[0] - b[0])
        if abs(w) < .004 * max(.05, math.dist(a, c)) or math.dist(a, c) < least:
            o.pop(i)
            i = max(0, i - 1)
        else:
            i += 1
    return o


def sound(Q, thin=.07):
    """the shape without its thin tips and its folds: one or more simple shapes. Upright strips between all its corners, put together again where they touch"""
    X = sorted({round(p[0], 5) for p in Q})
    done, open_ = [], []                                       # a piece: [lower corners, upper corners]
    for a, b in zip(X, X[1:]):
        if b - a < 1e-4:
            continue
        m, cross = (a + b) / 2, []
        for i, p in enumerate(Q):
            q = Q[(i + 1) % len(Q)]
            if (p[0] - m) * (q[0] - m) < 0:
                k = (q[1] - p[1]) / (q[0] - p[0])
                cross.append((p[1] + k * (m - p[0]), p[1] + k * (a - p[0]), p[1] + k * (b - p[0])))
        cross.sort()
        now = []
        for lo, hi in zip(cross[::2], cross[1::2]):
            x0, x1, l0, l1, h0, h1 = a, b, lo[1], lo[2], hi[1], hi[2]
            d0, d1 = h0 - l0, h1 - l1
            if max(d0, d1) <= thin:
                continue
            if d0 < thin:                                       # blunt the tip
                t = (thin - d0) / (d1 - d0)
                x0, l0, h0 = mix(a, b, t), mix(l0, l1, t), mix(h0, h1, t)
            elif d1 < thin:
                t = (thin - d1) / (d0 - d1)
                x1, l1, h1 = mix(b, a, t), mix(l1, l0, t), mix(h1, h0, t)
            for e in open_:
                (xl, zl), (_, zh) = e[0][-1], e[1][-1]
                if abs(xl - x0) < 1e-6 and min(zh, h0) - max(zl, l0) > thin and not any(e is o for o in now):
                    break
            else:
                e = [[], []]
                done.append(e)
            e[0] += [(x0, l0), (x1, l1)]
            e[1] += [(x0, h0), (x1, h1)]
            now.append(e)
        open_ = now
    return [tidy(lo + hi[::-1], .06) for lo, hi in done]


def narrow(Q, b):
    """the shape, smaller by b all round"""
    n, o = len(Q), []
    for i, p in enumerate(Q):
        a, c = Q[i - 1], Q[(i + 1) % n]
        u, v = (p[0] - a[0], p[1] - a[1]), (c[0] - p[0], c[1] - p[1])
        lu, lv = math.hypot(*u) or 1, math.hypot(*v) or 1
        m, k = (-u[1] / lu, u[0] / lu), (-v[1] / lv, v[0] / lv)
        s = max(.35, 1 + m[0] * k[0] + m[1] * k[1])
        o.append((p[0] + b * (m[0] + k[0]) / s, p[1] + b * (m[1] + k[1]) / s))
    return o


def starry(Q, m):
    """whether all of the shape's edges are seen from m"""
    return all((Q[i][0] - m[0]) * (Q[(i + 1) % len(Q)][1] - m[1]) - (Q[(i + 1) % len(Q)][0] - m[0]) * (Q[i][1] - m[1]) > 1e-6 for i in range(len(Q)))


def ears(Q):
    """triangles of a shape with dents"""
    I, T = list(range(len(Q))), []

    def turn(a, b, c):
        return (Q[b][0] - Q[a][0]) * (Q[c][1] - Q[a][1]) - (Q[b][1] - Q[a][1]) * (Q[c][0] - Q[a][0])
    while len(I) > 3:
        best = None
        for i in range(len(I)):
            a, b, c = I[i - 1], I[i], I[(i + 1) % len(I)]
            if turn(a, b, c) <= 1e-9 or any(k not in (a, b, c) and turn(a, b, k) > -1e-9 and turn(b, c, k) > -1e-9 and turn(c, a, k) > -1e-9 for k in I):
                continue
            r = turn(a, b, c) / max(1e-9, math.dist(Q[a], Q[c]) ** 2)
            if best is None or r > best[0]:
                best = r, i, (a, b, c)
        if best is None:
            return T
        T.append(best[2])
        I.pop(best[1])
    T.append(tuple(I))
    return T


class Model:
    def __init__(self):
        self.p, self.t, self.stones = [], [], 0       # points: place 3, normal 3, picture 2, light 3, grounds 4; triangles

    def add(self, pts, tris, uv, paint, inside=0):
        """one smooth lump of points and triangles; the normals are those of the faces round a point, the big ones count most"""
        N = [[0.0, 0.0, 0.0] for _ in pts]
        keep = []
        for a, b, c in tris:
            p, q, r = pts[a], pts[b], pts[c]
            ux, uy, uz, vx, vy, vz = q[0] - p[0], q[1] - p[1], q[2] - p[2], r[0] - p[0], r[1] - p[1], r[2] - p[2]
            n = uy * vz - uz * vy, uz * vx - ux * vz, ux * vy - uy * vx
            if n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-14:
                continue
            keep.append((a, b, c))
            for i in (a, b, c):
                m = N[i]
                m[0] += n[0]
                m[1] += n[1]
                m[2] += n[2]
        k = len(self.p)
        for i_, (q, n, w) in enumerate(zip(pts, N, uv)):
            l = math.sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]) or 1
            n = n[0] / l, n[1] / l, n[2] / l
            look = paint(q, n)
            if inside and i_ < inside:
                look = paint.inside(look)
            self.p.append((*q, *n, *w, *look))
        self.t += [(a + k, b + k, c + k) for a, b, c in keep]


class Bridge:
    """arches: one or an odd number; span: clear width of the (middle) arch; rise: how high it is from where it begins; clear: width of the way between the parapets; hump: how much higher the way is in the middle"""
    DEFAULT = dict(arches=1, span=9.0, side=8.0, rise=2.4, between=1.5, clear=6.6, thick=.42, hump=.9, length=21.0, parapet=.62, coping=.20, cover=.20, ring=.56, wedge=.33, deep=.75, pillar=.85, pillar_up=.24, course=(.24, .42), block=(1.2, 2.7),
                   proud=.045, joint=.011, out=.022, loose=.008, bulge=.016, moss=.25, damp=1.0, string=0.0, nose=0.0, split=.16, tints=((1, .97, .92),), bright=(.84, 1.1), seed=1, ragged=.12, gap=.016, chip=.009, step=.21, inner=(.26, .60), edge=.013, deepest=.38)

    def __init__(self, detail=FINE, **numbers):
        unknown = set(numbers) - set(self.DEFAULT)
        if unknown:
            raise ValueError('unknown: ' + ', '.join(sorted(unknown)))
        self.__dict__.update(self.DEFAULT)
        self.__dict__.update(numbers)
        self.detail, self.luck, self.m = detail, random.Random(self.seed), Model()
        self.half = self.clear / 2 + self.thick                 # where the walls' outsides are
        self.L = self.length / 2
        n = self.arches
        self.crown = self.hump - self.cover - self.ring         # the underside of the middle arch at its highest
        self.spring = self.crown - self.rise                    # where the arches begin
        self.ground = self.spring - self.deep                   # how far down the walls go
        self.arch = []
        for i in range(n):
            k = i - (n - 1) // 2
            s = self.span if k == 0 else self.side
            x = 0.0 if k == 0 else math.copysign(self.span / 2 + self.between + (abs(k) - 1) * (self.side + self.between) + self.side / 2, k)
            top = self.way(x) - self.cover - self.ring - (.04 if k else 0)
            r = top - self.spring
            R = (s * s / 4 + r * r) / (2 * r)
            self.arch.append(dict(x=x, s=s, r=R, z=top - R, half=math.asin(min(1.0, s / 2 / R)) if r <= s / 2 + 1e-6 else math.pi - math.asin(s / 2 / R)))
        self._wedges()
        self.lines = self._courses()

    # ---- the big lines
    def way(self, x):
        """how high the way is"""
        return self.hump * (.5 + .5 * math.cos(math.pi * max(-1.0, min(1.0, x / self.L))))

    def top(self, x):
        """how high the walls are, without their coping"""
        return self.way(x) + self.parapet

    def _courses(self):
        """the lines between the courses, as pairs: how far from the ground (0) to the way (1), and how far above that"""
        def split(h, lo, hi):
            o = [0.0]
            while o[-1] < h - 1e-6:
                o.append(o[-1] + self.luck.uniform(lo, hi))
            n = len(o) - 1
            if n > 1 and h - o[-2] < .55 * lo:
                o.pop()
            k = h / o[-1]
            return [v * k for v in o]
        lo, hi = self.course
        A = split(-self.ground, lo, hi)
        A = [(v / -self.ground, 0.0) for v in A]
        if self.string:
            A[-1] = (1.0, -self.string)
            A.append((1.0, 0.0))
        return A + [(1.0, v) for v in split(self.parapet, min(lo, .8 * self.parapet), min(hi, self.parapet))[1:]]

    def line(self, k, x):
        f, up = self.lines[k]
        return self.ground * (1 - f) + self.way(x) * f ** 1.6 + up

    # ---- the wedge stones
    def _wedges(self):
        for a in self.arch:
            n = max(5, round(2 * a['half'] * a['r'] / self.wedge))
            n += 1 - n % 2
            w = [self.luck.uniform(1 - self.ragged, 1 + self.ragged) for _ in range(n)]
            k, at, e = 2 * a['half'] / sum(w), -a['half'], []
            for q in w:
                e.append(at)
                at += q * k
            e.append(a['half'])
            a['at'] = e                                         # angles of the joints, 0 = the crown
            a['long'] = [(self.ring * (1 + self.ragged * self.luck.uniform(-1.1, 2.0)) if abs(e[i] + e[i + 1]) > .02 else self.ring * 1.12) for i in range(n)]

    def on(self, a, w, r):
        return a['x'] + math.sin(w) * r, a['z'] + math.cos(w) * r

    def _outer(self, a, i):
        """the two outer corners of a wedge stone; near the crown it goes up to the next line between two courses where hardly any room is left, so that no thin stones are needed there"""
        W, long_ = (a['at'][i], a['at'][i + 1]), a['r'] + a['long'][i]
        if max(map(abs, W)) < .8:
            for k in range(1, len(self.lines)):
                o = []
                for w in W:
                    r = long_
                    for _ in range(4):
                        r = (self.line(k, a['x'] + math.sin(w) * r) - a['z']) / math.cos(w)
                    o.append(r)
                if all(-.05 < r - long_ < .115 for r in o):
                    return [self.on(a, w, r - self.joint) for w, r in zip(W, o)]
        return [self.on(a, w, long_) for w in W]

    def region(self):
        """the wall as one shape, without the arches and their rings (against the clock)"""
        x0, j = self.L, self.joint
        P = [(-x0, self.ground)]
        for a in self.arch:
            P += [(a['x'] - a['s'] / 2, self.ground), (a['x'] - a['s'] / 2, self.spring)]
            for i in range(len(a['at']) - 1):
                for (x, z) in self._outer(a, i):
                    d = math.hypot(x - a['x'], z - a['z'])
                    P.append((a['x'] + (x - a['x']) * (d + 2 * j) / d, a['z'] + (z - a['z']) * (d + 2 * j) / d))
            P += [(a['x'] + a['s'] / 2, self.spring), (a['x'] + a['s'] / 2, self.ground)]
        P.append((x0, self.ground))
        n = 60
        return P + [(x0 - 2 * x0 * i / n, self.top(x0 - 2 * x0 * i / n)) for i in range(n + 1)]

    # ---- one stone
    def paint(self, tint, tone=0.0, moss=0.0):
        """what a stone looks like: its own light, and at each point the dirt and the moss of that place"""
        s = self.seed * 7

        def at(p, n):
            damp = self.damp * ease(self.spring + .75, self.spring - .25, p[2] + .30 * cloud(p[0] * 1.3, p[1] * 1.3, p[2] * 1.3, s))
            run = cloud(p[0] * 3.1, p[1] * 3.1, p[2] * .35, s + 1) + .5 * cloud(p[0] * 8, p[1] * 8, p[2] * .9, s + 2)      # water has run down here
            streak = ease(.05, .75, run)
            up = ease(.35, .9, n[2])
            under = ease(-.15, -.8, n[2])
            c = cloud(p[0] * .8, p[1] * .8, p[2] * .8, s + 3) + .6 * cloud(p[0] * 2.7, p[1] * 2.7, p[2] * 2.7, s + 4)
            g = self.moss * (1.7 * up + 1.1 * damp + .35) + moss
            m = ease(.55, 1.2, g + .50 * c) * (1 - .8 * under)
            d = min(1.0, max(0.0, tone + .85 * damp + .55 * streak + .4 * under + .22 * c))
            k = (1 - .42 * damp) * (1 - .20 * streak) * (1 - .22 * under) * (1 + .09 * c)
            return tint[0] * k, tint[1] * k, tint[2] * k, (1 - m) * (1 - d), (1 - m) * d, m, 0.0

        def inside(l):                                         # deep in a joint
            e, m = self.deepest, min(1.0, l[5] + .35 * self.moss)
            return l[0] * e, l[1] * e, l[2] * e, 0.0, 1 - m, m, 0.0
        at.inside = inside
        return at

    def tint(self):
        t, k = self.luck.choice(self.tints), self.luck.uniform(*self.bright)
        return tuple(v * k * self.luck.uniform(.99, 1.01) for v in t)

    def stone(self, frame, Q, face, back, paint, bevel=.013, bulge=None, least=.010, flat=False):
        """a stone with the outline Q in the plane of frame (origin, right, up, outwards), its face so far out, its sides reaching back so far; flat: without a lump in its middle, for places in the dark"""
        L, bulge = self.luck, self.bulge if bulge is None else bulge
        Q = tidy(Q)
        if len(Q) < 3:
            return False
        A = area(Q)
        round_ = sum(math.dist(Q[i], Q[i - 1]) for i in range(len(Q)))
        if A < least or 2 * A / round_ < .028:
            return False
        o, r, u, n = frame
        O = []
        for i, p in enumerate(Q):                              # its edges are broken: a point every hand's breadth, each a little off the line, most of them inwards; and corners are gone here and there
            q, b4 = Q[(i + 1) % len(Q)], Q[i - 1]
            l, l0 = math.dist(p, q), math.dist(p, b4)
            c = L.uniform(.010, .034) if L.random() < .62 and min(l, l0) > .16 and not flat else 0
            if c:
                O += [(mix(p[0], b4[0], c / l0), mix(p[1], b4[1], c / l0)), (mix(p[0], q[0], c / l * L.uniform(.6, 1.4)), mix(p[1], q[1], c / l * L.uniform(.6, 1.4)))]
            else:
                O.append(p)
            m = int(l / self.step) if not flat else 0
            for e in range(1, m + 1):
                t, d = (e + L.uniform(-.22, .22)) / (m + 1), L.uniform(-.30, 1) * self.chip
                O.append((mix(p[0], q[0], t) - (q[1] - p[1]) / l * d, mix(p[1], q[1], t) + (q[0] - p[0]) / l * d))
        k, bevel = len(O), min(bevel, .55 * A / round_)
        put = lambda q, d: (o[0] + r[0] * q[0] + u[0] * q[1] + n[0] * d, o[1] + r[1] * q[0] + u[1] * q[1] + n[1] * d, o[2] + r[2] * q[0] + u[2] * q[1] + n[2] * d)
        du, dv, way = L.uniform(0, 2), L.uniform(0, 2), L.choice((1, -1))
        pic = lambda q: (du + way * q[0], dv - way * q[1])
        lean, tilt = L.uniform(-.02, .02), L.uniform(-.025, .025)
        m = middle(O)
        f = lambda q: face + lean * (q[0] - m[0]) + tilt * (q[1] - m[1])
        bare = None
        if self.detail != FINE:                                # from some way off: the bare face. All lots are drawn as for a full stone, so that every stone keeps its place, size and colour
            I = narrow(Q, .3 * bevel)
            bare = [put(q, f(q)) for q in I], [(0, i, i + 1) for i in range(1, len(I) - 1)] if starry(I, middle(I)) else ears(I), [pic(q) for q in I]
        for _ in range(5):                                     # a bevel that fits: no edge may turn round
            I = narrow(O, bevel)
            if all((I[(i + 1) % k][0] - I[i][0]) * (O[(i + 1) % k][0] - O[i][0]) + (I[(i + 1) % k][1] - I[i][1]) * (O[(i + 1) % k][1] - O[i][1]) > 0 for i in range(k)):
                break
            bevel *= .5
        far = 1 + (face - back) / max(bevel, .004)
        side = [pic((e[0] + (q[0] - e[0]) * far, e[1] + (q[1] - e[1]) * far)) for q, e in zip(O, I)]      # the picture on the sides: as if they were folded up into the plane, so that nothing is stretched
        if flat or not starry(I, m) or area(I) < .3 * A:       # with a dent: no lump in the middle either
            T = ears(I)
            if not T:
                return False
            P, W = [put(q, back) for q in O] + [put(q, f(q)) for q in I], side + [pic(q) for q in I]
            T = [(a + k, b + k, c + k) for a, b, c in T]
        else:
            X = L.uniform(0, 90)                               # its face is broken stone: it comes out behind the edge and has hollows and knobs a hand wide
            knob = lambda q: cloud(q[0] * 5.2 + X, q[1] * 5.2, X, 3) + .5 * cloud(q[0] * 11 + X, q[1] * 11, X, 4)
            big = min(1.0, math.sqrt(A) / .5)
            R = [I] + [[(mix(q[0], m[0], t), mix(q[1], m[1], t)) for q, t in ((q, w + L.uniform(-.05, .05)) for q in I)] for w in self.inner]      # each on its way to the middle: so their order round it stays
            P, W = [put(q, back) for q in O] + [put(q, f(q) + L.uniform(-.5, .2) * .4 * bulge) for q in I], side + [pic(q) for q in I]
            for ring, out in zip(R[1:], (.70, 1.0) if len(self.inner) > 1 else (.92,)):
                P += [put(q, f(q) + bulge * big * (out + .62 * knob(q))) for q in ring]
                W += [pic(q) for q in ring]
            P.append(put(m, f(m) + bulge * big * (1 + .62 * knob(m))))
            W.append(pic(m))
            n_ = len(self.inner)
            T = [((n_ + 1) * k + i, (n_ + 1) * k + (i + 1) % k, (n_ + 2) * k) for i in range(k)]
            turn = lambda a, b, c: (b[0] - a[0]) * (c[1] - a[1]) - (b[1] - a[1]) * (c[0] - a[0])
            for h in range(n_):
                Y, Z, y, z = R[h], R[h + 1], (h + 1) * k, (h + 2) * k
                for i in range(k):
                    j = (i + 1) % k
                    one, two = min(turn(Y[i], Y[j], Z[j]), turn(Y[i], Z[j], Z[i])), min(turn(Y[i], Y[j], Z[i]), turn(Y[j], Z[j], Z[i]))      # the better of the two ways to cut a square in two: no triangle may turn its back
                    T += [(y + i, y + j, z + j), (y + i, z + j, z + i)] if one >= two else [(y + i, y + j, z + i), (y + j, z + j, z + i)]
        for i in range(k):
            j = (i + 1) % k
            T += [(i, j, k + j), (i, k + j, k + i)]
        self.m.add(*(bare or (P, T, W)), paint, None if bare else k)
        self.m.stones += 1
        return True

    def lump(self, x, y, z0, z1, wx, wy, paint, bevel=.024, dome=0.0, out=.012, under=False):
        """a whole stone, seen from all sides: a box with broken edges; dome: how much its top bulges; under: seen from below, too"""
        L = self.luck
        e = bevel * 1.3
        ring = []
        for sx, sy in ((-1, -1), (1, -1), (1, 1), (-1, 1)):
            a, b = sx * wx / 2 + L.uniform(-out, out), sy * wy / 2 + L.uniform(-out, out)
            ring += [(a, b - sy * e), (a - sx * e, b)] if sx * sy > 0 else [(a - sx * e, b), (a, b - sy * e)]     # against the clock, seen from above
        R = []
        for i in range(8):                                     # one more point on every long side
            a, b = ring[i], ring[(i + 1) % 8]
            R.append(a)
            if i % 2 == 1:
                t, d, l = L.uniform(.35, .65), L.uniform(.1, 1) * self.bulge, math.dist(a, b)
                R.append((mix(a[0], b[0], t) + (b[1] - a[1]) / l * d, mix(a[1], b[1], t) - (b[0] - a[0]) / l * d))
        n = len(R)
        lv = [(z0, 1 - 2.2 * bevel / wx), (z0 + bevel, 1.0), (mix(z0, z1, L.uniform(.4, .6)), 1 + .6 * self.bulge / wx), (z1 - bevel, 1.0), (z1, 1 - 2.2 * bevel / wx)]
        if dome:
            lv += [(z1 + .55 * dome, .72), (z1 + .9 * dome, .38)]
        P, W, T, w = [], [], [], [0.0]
        for i in range(n):
            w.append(w[-1] + math.dist(R[i], R[(i + 1) % n]))
        du, dv = L.uniform(0, 2), L.uniform(0, 2)
        for z, s in lv:
            for i in range(n + 1):
                q = R[i % n]
                P.append((x + q[0] * s, y + q[1] * s, z + (L.uniform(-1, 1) * .3 * out if z not in (z0, z1) and i < n else 0)))
                W.append((du + w[i], dv - z - (1 - s) * wx * .5))
            P[-1] = P[-1 - n]
        if self.detail != FINE:
            c = [(-wx / 2, -wy / 2), (wx / 2, -wy / 2), (wx / 2, wy / 2), (-wx / 2, wy / 2)]
            for i in range(4):
                a, b = c[i], c[(i + 1) % 4]
                l = math.dist(a, b)
                P = [(x + a[0], y + a[1], z0), (x + b[0], y + b[1], z0), (x + b[0], y + b[1], z1), (x + a[0], y + a[1], z1)]
                self.m.add(P, [(0, 1, 2), (0, 2, 3)], [(0, -z0), (l, -z0), (l, -z1), (0, -z1)], paint)
            if dome:
                self.m.add([(x + a, y + b, z1) for a, b in c] + [(x, y, z1 + dome)], [(i, (i + 1) % 4, 4) for i in range(4)], [(a, -b) for a, b in c] + [(0, 0)], paint)
            self.m.stones += 1
            return
        N = n + 1
        for k in range(len(lv) - 1):
            for i in range(n):
                a, b = k * N + i, k * N + i + 1
                T += [(a, b, b + N), (a, b + N, a + N)]
        self.m.add(P, T, W, paint)
        if under:
            q = P[:n]
            self.m.add(q + [(x, y, z0)], [((i + 1) % n, i, n) for i in range(n)], [(du + a[0], dv - a[1]) for a in q] + [(du + x, dv - y)], paint)
        t = (len(lv) - 1) * N                                    # the top
        q = P[t:t + n]
        self.m.add(q + [(x, y, lv[-1][0] + (.1 * dome if dome else .3 * bevel))], [(i, (i + 1) % n, n) for i in range(n)], [(du + a[0], dv - a[1]) for a in q] + [(du + x, dv - y)], paint)
        self.m.stones += 1

    # ---- the parts
    def _lengths(self, w, h, before, x0):
        """joints between stones along a stretch w, no joint close above one of the course below"""
        L, best = self.luck, None
        for _ in range(10):
            o = [0.0]
            while o[-1] < w - 1e-6:
                o.append(o[-1] + h * L.uniform(*self.block))
            n = len(o) - 1
            if n > 1 and w - o[-2] < .5 * h * self.block[0]:
                o.pop()
            k = w / o[-1]
            o = [x0 + v * k for v in o]
            s = min((abs(a - b) for a in o[1:-1] for b in before), default=9)
            if best is None or s > best[0]:
                best = s, o
            if s > .28 * h:
                break
        return best[1]

    def _gaps(self, k):
        """where a course has stones: stretches along x, reaching a little into the arches' rings"""
        o, at = [], -self.L + .3 * self.pillar
        for a in self.arch:
            e = []
            for s in (-1, 1):
                x = a['x'] + s * a['s'] / 2
                for _ in range(6):
                    z = .5 * (self.line(k, x) + self.line(k + 1, x))
                    if z < self.spring:
                        w = a['s'] / 2
                    else:
                        r = a['r'] + .8 * self.ring     # courses that may pass over the crown go through; the ring cuts them
                        w = math.sqrt(max(0.0, r * r - (z - a['z']) ** 2)) if z > a['z'] or a['half'] < math.pi / 2 else r
                        if z - a['z'] > r:
                            w = 0.0
                    x = a['x'] + s * w
                e.append(w)
            if min(e) > 0:
                o.append((at, a['x'] - e[0], True))
                at = a['x'] + e[1]
        o.append((at, self.L - .3 * self.pillar, False))
        return o

    def walls(self):
        P, L = self.region(), self.luck
        for side in (1, -1):
            # seen from outside, right is +x on the side of -y
            f = ((0, side * self.half, 0), (-side, 0, 0), (0, 0, 1), (0, side, 0))
            before = []
            for k in range(len(self.lines) - 1):
                now = []
                belt = self.string and self.lines[k + 1] == (1.0, 0.0) and self.lines[k][1] < 0
                G = [(-self.L + .3 * self.pillar, self.L - .3 * self.pillar, False)] if belt else self._gaps(k)
                for gi, (x0, x1, _) in enumerate(G):
                    h = self.line(k + 1, .5 * (x0 + x1)) - self.line(k, .5 * (x0 + x1))
                    J = self._lengths(x1 - x0, max(h, .2) if not belt else .34, before, x0)
                    now += J
                    J = [J[0] - (.7 if gi else 0)] + J[1:-1] + [J[-1] + (.7 if gi < len(G) - 1 else 0)]
                    for a, b in zip(J, J[1:]):
                        parts = [(a, b, 0.0, 1.0)]
                        if not belt and h > .34 and b - a > .34 and L.random() < self.split:
                            t = L.uniform(.42, .58)
                            parts = [(a, b, 0.0, t)]
                            if b - a > .62 and L.random() < .6:
                                s = mix(a, b, L.uniform(.35, .65))
                                parts += [(a, s, t, 1.0), (s, b, t, 1.0)]
                            else:
                                parts.append((a, b, t, 1.0))
                        for a_, b_, u, v in parts:
                            j = self.joint * L.uniform(.7, 1.5)
                            z = lambda x, t: mix(self.line(k, x), self.line(k + 1, x), t)
                            g = lambda: L.uniform(-.6, .6) * self.loose
                            K = [(a_ + j + g(), z(a_, u) + j + g()), (b_ - j + g(), z(b_, u) + j + g()), (b_ - j + g(), z(b_, v) - j + g()), (a_ + j + g(), z(a_, v) - j + g())]
                            Q = cut(P, K)
                            if not Q:
                                continue
                            for Q in [Q] if len(tidy(Q)) == 4 and area(Q) > .98 * area(K) else sound(Q):
                                if side > 0:
                                    Q = [(-x, y) for x, y in reversed(Q)]
                                self.stone(f, Q, (.05 if belt else 0) + self.out * L.uniform(-.7, 1), -.05, self.paint(self.tint(), L.choice((0, 0, .1, .35))), bevel=self.edge)
                before = now
            self._mortar(side)

    def _mortar(self, side):
        """what is seen in the joints: a dark wall behind the stones"""
        n = 90
        y, dark = side * (self.half - self.gap), self.paint((.46, .43, .38), .9, .25 * self.moss)
        inside = lambda x: any(abs(x - a['x']) < a['s'] / 2 + .013 for a in self.arch)
        X = sorted([x for x in (-self.L + 2 * self.L * i / n for i in range(n + 1)) if not inside(x)] + [a['x'] + s * (a['s'] / 2 + e) for a in self.arch for s in (-1, 1) for e in (.012, .0121)] + [self.on(a, w, a['r'] + .012)[0] for a in self.arch for w in a['at'][1:-1]])
        chain = {round(self.on(a, w, a['r'] + .012)[0], 6): self.on(a, w, a['r'] + .012)[1] for a in self.arch for w in a['at'][1:-1]}
        chain.update({round(a['x'] + s * (a['s'] / 2 + .012), 6): self.spring + .02 for a in self.arch for s in (-1, 1)})
        low = lambda x: chain.get(round(x, 6), self.ground)
        P = [(x, y, z) for x in X for z in (low(x), max(low(x) + .01, self.top(x)))]
        T = []
        for i in range(len(X) - 1):
            a, b, c, d = 2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1
            T += [(a, b, c), (a, c, d)] if side < 0 else [(a, c, b), (a, d, c)]
        self.m.add(P, T, [(q[0], -q[2]) for q in P], dark)

    def rings(self):
        L = self.luck
        for side in (1, -1):
            f = ((0, side * self.half, 0), (-side, 0, 0), (0, 0, 1), (0, side, 0))
            for a in self.arch:
                for i in range(len(a['at']) - 1):
                    j = self.joint * .8
                    w0, w1 = a['at'][i] + j / a['r'], a['at'][i + 1] - j / a['r']
                    (x0, z0), (x1, z1) = self._outer(a, i)
                    e = 2 * self.joint / max(.1, math.dist((x0, z0), (x1, z1)))
                    Q = [self.on(a, w1, a['r']), self.on(a, w0, a['r']), (mix(x0, x1, e), mix(z0, z1, e)), (mix(x1, x0, e), mix(z1, z0, e))]
                    # against the clock seen from -y: inner right, inner left are below; order them so
                    Q = [Q[1], Q[0], Q[3], Q[2]]
                    if side > 0:
                        Q = [(-x, y) for x, y in reversed(Q)]
                    self.stone(f, Q, self.proud + .6 * self.out * L.uniform(-1, 1), -.05, self.paint(self.tint(), L.choice((0, .1, .25))), bevel=self.edge)

    def _edge(self, a, side):
        """a narrow strip at the back of the stones round an opening, for whoever looks out of it from under the bridge"""
        y, e = side * (self.half - .048), .09
        In, Out = [(a['x'] - a['s'] / 2, self.ground)] + [self.on(a, w, a['r']) for w in a['at']] + [(a['x'] + a['s'] / 2, self.ground)], [(a['x'] - a['s'] / 2 - e, self.ground)] + [self.on(a, w, a['r'] + e) for w in a['at']] + [(a['x'] + a['s'] / 2 + e, self.ground)]
        P, T = [(x, y, z) for q in zip(In, Out) for x, z in q], []
        for i in range(len(In) - 1):
            p, q = 2 * i, 2 * i + 2
            T += [(p, p + 1, q + 1), (p, q + 1, q)] if side < 0 else [(p, q + 1, p + 1), (p, q, q + 1)]
        for e, t in ((0, T), (.0015 * side, [(a_, c_, b_) for a_, b_, c_ in T])):      # and one the other way round, for the joints of the ring
            self.m.add([(q[0], q[1] + e, q[2]) for q in P], t, [(q[0], -q[2]) for q in P], self.paint((.6, .56, .5), .8))

    def barrels(self):
        """the underside of the arches and the walls beneath them"""
        L, W = self.luck, self.half - .01
        for a in self.arch:
            self._edge(a, -1)
            self._edge(a, 1)
            for i in range(len(a['at']) - 1):
                w0, w1 = a['at'][i], a['at'][i + 1]
                (x0, z0), (x1, z1) = self.on(a, w0, a['r']), self.on(a, w1, a['r'])
                l = math.dist((x0, z0), (x1, z1))
                t = ((x1 - x0) / l, 0, (z1 - z0) / l)
                n = (t[2], 0, -t[0])                             # towards the middle of the arch
                self._row(((x0, 0, z0), (0, 1, 0), t, n), -W, W, 0, l, .95)
            for s in (-1, 1):                                    # the walls the arch stands on; they look into the opening
                x = a['x'] + s * a['s'] / 2
                n = max(1, round((self.spring - self.ground) / .38))
                f = ((x, 0, 0), (0, s, 0), (0, 0, 1), (-s, 0, 0))
                for k in range(n):
                    self._row(f, -W, W, mix(self.ground, self.spring, k / n), mix(self.ground, self.spring, (k + 1) / n), 1.0)

    def _row(self, f, u0, u1, v0, v1, size):
        """a row of plain stones in a plane, from u0 to u1; the plane's right and up must make its outwards"""
        L = self.luck
        r, u, n = f[1], f[2], f[3]
        c = (r[1] * u[2] - r[2] * u[1], r[2] * u[0] - r[0] * u[2], r[0] * u[1] - r[1] * u[0])
        if sum(p * q for p, q in zip(c, n)) < 0:
            f, u0, u1 = (f[0], tuple(-v for v in r), u, n), -u1, -u0
        o = [u0]
        while o[-1] < u1 - .3 * size:
            o.append(o[-1] + size * L.uniform(.55, 1.15))
        o[-1] = u1
        for a, b in zip(o, o[1:]):
            j = self.joint * .8
            self.stone(f, [(a + j, v0 + j), (b - j, v0 + j), (b - j, v1 - j), (a + j, v1 - j)], self.out * L.uniform(-.9, .25), -.04, self.paint(self.tint(), .1), bevel=.02, flat=True)
        self.m.add([tuple(f[0][k] + f[1][k] * p + f[2][k] * q - f[3][k] * self.gap for k in range(3)) for p, q in ((u0, v0 - .035), (u1, v0 - .035), (u1, v1 + .035), (u0, v1 + .035))], [(0, 1, 2), (0, 2, 3)], [(u0, -v0), (u1, -v0), (u1, -v1), (u0, -v1)], self.paint((.5, .47, .42), .9))

    def parapets(self):
        """the insides of the parapets, and the rounded stones on top"""
        L, x1 = self.luck, self.L - .3 * self.pillar
        K = [k for k in range(len(self.lines)) if self.lines[k][0] == 1.0 and self.lines[k][1] >= 0]
        for side in (1, -1):
            y = side * self.clear / 2
            f = ((0, y, 0), (side, 0, 0), (0, 0, 1), (0, -side, 0))
            before = []
            for k in K[:-1]:
                h = self.lines[k + 1][1] - self.lines[k][1]
                J = self._lengths(2 * x1, max(h, .2), before, -x1)
                before = J
                for a, b in zip(J, J[1:]):
                    j = self.joint * L.uniform(.7, 1.5)
                    lo = -.12 if k == K[0] else j
                    Q = [(a + j, self.line(k, a) + lo), (b - j, self.line(k, b) + lo), (b - j, self.line(k + 1, b) - j), (a + j, self.line(k + 1, a) - j)]
                    if side < 0:
                        Q = [(-x, z) for x, z in reversed(Q)]
                    self.stone(f, Q, .7 * self.out * L.uniform(-.7, .8), -.05, self.paint(self.tint(), L.choice((0, .1, .35))))
            n = 60
            X = [-self.L + 2 * self.L * i / n for i in range(n + 1)]
            P = [(x, y + side * self.gap, z) for x in X for z in (self.way(x) - .1, self.top(x))]
            T = []
            for i in range(n):
                a, b, c, d = 2 * i, 2 * i + 2, 2 * i + 3, 2 * i + 1
                T += [(a, b, c), (a, c, d)] if side > 0 else [(a, c, b), (a, d, c)]
            self.m.add(P, T, [(q[0], -q[2]) for q in P], self.paint((.46, .43, .38), .9, .25 * self.moss))
            J, mid = [-x1], side * (self.half - self.thick / 2)
            while J[-1] < x1:
                J.append(J[-1] + L.uniform(.55, 1.05) * (1 if self.thick > .38 else .8))
            k = 2 * x1 / (J[-1] - J[0])
            J = [-x1 + (v + x1) * k for v in J]
            for a, b in zip(J, J[1:]):
                self._cope(a, b, mid)
            for x in J[1:-1]:
                self._between(x, mid)

    def _between(self, x, y):
        """the mortar between two of the stones on top: else one looks right through the joint"""
        if self.detail != FINE:
            return
        h, w, e = self.coping, self.thick / 2 + .055, self.joint + .02
        P = [(v, y + q * w, self.top(v) - .01 + t * h) for v in (x - e, x + e) for q, t in ((-.84, 0), (-.66, .64), (.66, .64), (.84, 0))]
        self.m.add(P, [t for i in range(3) for t in ((i, 4 + i, 5 + i), (i, 5 + i, 1 + i))], [(q[0], q[1] + q[2]) for q in P], self.paint((.46, .43, .38), .9, .25 * self.moss))

    def _cope(self, a, b, y):
        L, h, w = self.luck, self.coping, self.thick / 2 + .055
        paint = self.paint(self.tint(), L.choice((0, .1, .2)), .06 * self.moss)
        S = [(-w, 0), (-w, .45 * h), (-.80 * w, .74 * h), (-.36 * w, .96 * h), (.36 * w, .96 * h), (.80 * w, .74 * h), (w, .45 * h), (w, 0)]
        g, dy, dz = self.joint * .8, L.uniform(-1, 1) * self.loose, L.uniform(-.5, .8) * self.loose
        S = [(q[0] + L.uniform(-1, 1) * self.loose, q[1] + L.uniform(-.7, .7) * self.loose if q[1] else 0) for q in S]
        cuts = [(a + g, .90), (a + g + .022, 1.0), (mix(a, b, L.uniform(.4, .6)), 1 + L.uniform(0, .6) * self.bulge / w), (b - g - .022, 1.0), (b - g, .90)]
        if self.detail != FINE:
            S, cuts = [S[0], S[1], S[3], S[4], S[6], S[7]], [(a, 1.0), (b, 1.0)]
        P, W, n = [], [], len(S)
        l = [0.0]
        for i in range(n - 1):
            l.append(l[-1] + math.dist(S[i], S[i + 1]))
        du, dv = L.uniform(0, 2), L.uniform(0, 2)
        for x, s in cuts:
            z = self.top(x) - .005
            for i, q in enumerate(S):
                P.append((x, y + dy + q[0] * s, z + dz + .4 * h + (q[1] - .4 * h) * s if q[1] > 0 else z))
                W.append((du + x, dv + l[i]))
        T = []
        for k in range(len(cuts) - 1):
            for i in range(n - 1):
                p, q = k * n + i, (k + 1) * n + i
                T += [(p, q, q + 1), (p, q + 1, p + 1)]
        if self.detail == FINE:                                  # its two ends
            e = (len(cuts) - 1) * n
            for i in range(1, n - 1):
                T += [(0, i, i + 1), (e, e + i + 1, e + i)]
        self.m.add(P, T, W, paint)
        E = [(x, y + dy + q[0] * k, self.top(x) - .005) for x, k in cuts for q in (S[0], S[-1])]      # the underside of the little roof
        self.m.add(E, [t for i in range(len(cuts) - 1) for t in ((2 * i, 2 * i + 3, 2 * i + 2), (2 * i, 2 * i + 1, 2 * i + 3))], [(q[0], q[1]) for q in E], paint)
        self.m.stones += 1

    @staticmethod
    def _wrong(P, t, n):
        p, q, r = (P[i] for i in t)
        u, v = [q[i] - p[i] for i in range(3)], [r[i] - p[i] for i in range(3)]
        c = u[1] * v[2] - u[2] * v[1], u[2] * v[0] - u[0] * v[2], u[0] * v[1] - u[1] * v[0]
        return sum(a * b for a, b in zip(c, n)) < 0

    def pillars(self):
        L, w = self.luck, self.pillar
        for sx in (-1, 1):
            for sy in (-1, 1):
                x, y = sx * self.L, sy * (self.half - self.thick / 2)
                top = self.top(self.L) + self.coping + self.pillar_up
                z, k = -1.1, 0
                H = [L.uniform(.30, .46) * (1 if w > .7 else .8) for _ in range(int((top + 1.1) / .3))]
                n = max(3, round((top + 1.1) / (.38 if w > .7 else .3)))
                s = (top + 1.1) / sum(H[:n])
                for h in H[:n]:
                    h *= s
                    if L.random() < .55 and w > .6:              # two stones side by side, one way or the other
                        t = L.uniform(.4, .6)
                        for a, b in ((0, t), (t, 1)):
                            c = (mix(-w / 2, w / 2, (a + b) / 2), (b - a) * w - 2 * self.joint)
                            args = (x + c[0], y, z + self.joint, z + h - self.joint, c[1], w) if k % 2 else (x, y + c[0], z + self.joint, z + h - self.joint, w, c[1])
                            self.lump(*args, self.paint(self.tint(), L.choice((0, .1, .35))), out=.012)
                    else:
                        self.lump(x, y, z + self.joint, z + h - self.joint, w, w, self.paint(self.tint(), L.choice((0, .1, .35))), out=.012)
                    z += h
                    k += 1
                self.lump(x, y, top + self.joint, top + .15 * w + .01, w * 1.09, w * 1.09, self.paint(self.tint(), .1, .05 * self.moss), bevel=.025, dome=.11 * w, out=.01, under=True)
                c = w / 2 - .022                                 # what is seen in the joints
                for i in range(4):
                    p = [(-c, -c), (c, -c), (c, c), (-c, c)]
                    a, b = p[i], p[(i + 1) % 4]
                    self.m.add([(x + a[0], y + a[1], -1.1), (x + b[0], y + b[1], -1.1), (x + b[0], y + b[1], top + .05), (x + a[0], y + a[1], top + .05)], [(0, 1, 2), (0, 2, 3)], [(0, 1), (2 * c, 1), (2 * c, -1), (0, -1)], self.paint((.6, .56, .5), .8))

    def noses(self):
        """pointed stones in front of the pillars between the arches: they part the water"""
        if not self.nose:
            return
        L = self.luck
        for a, b in zip(self.arch, self.arch[1:]):
            x0, x1 = a['x'] + a['s'] / 2, b['x'] - b['s'] / 2
            top, m = self.spring + .42, (x0 + x1) / 2
            for side in (1, -1):
                y0, y1 = side * (self.half + .01), side * (self.half + self.nose)
                n = max(2, round((top - self.ground) / .4))
                for (xa, ya), (xb, yb) in (((x0, y0), (m, y1)), ((m, y1), (x1, y0))) if side < 0 else (((x1, y0), (m, y1)), ((m, y1), (x0, y0))):
                    l = math.hypot(xb - xa, yb - ya)
                    r = ((xb - xa) / l, (yb - ya) / l, 0)
                    f = ((xa, ya, 0), r, (0, 0, 1), (r[1], -r[0], 0))
                    for k in range(n):
                        z0, z1, j = mix(self.ground, top, k / n), mix(self.ground, top, (k + 1) / n), self.joint
                        t = L.uniform(.35, .65) * l if k % 2 else None
                        for u, v in ((0, t), (t, l)) if t else ((0, l),):
                            self.stone(f, [(u + (j if u else 0), z0 + j), (v - (j if v < l else 0), z0 + j), (v - (j if v < l else 0), z1 - j), (u + (j if u else 0), z1 - j)], .4 * self.out * L.uniform(-1, 1), -.04, self.paint(self.tint(), L.choice((.1, .35))))
                    self.m.add([(xa - r[1] * .03, ya + r[0] * .03, self.ground), (xb - r[1] * .03, yb + r[0] * .03, self.ground), (xb - r[1] * .03, yb + r[0] * .03, top), (xa - r[1] * .03, ya + r[0] * .03, top)], [(0, 1, 2), (0, 2, 3)], [(0, 1), (l, 1), (l, 0), (0, 0)], self.paint((.5, .47, .42), .9))
                # its roof: two leaning stones on a low belt
                e, up, low = .05, .42, .13
                A, B, C, D = (x0 - e, y0, top), (m, y1 + side * e, top), (x1 + e, y0, top), (m, y0, top + low + up)
                paint = lambda: self.paint(self.tint(), .15, .25 * self.moss)
                Z = [(A[0] + .04, A[1], top), (m, B[1] - side * .04, top), (C[0] - .04, C[1], top)]
                self.m.add(Z, [(0, 1, 2) if self._wrong(Z, (0, 1, 2), (0, 0, 1)) else (0, 2, 1)], [q[:2] for q in Z], paint())      # seen from below
                for p, q in ((A, B), (B, C)) if side < 0 else ((C, B), (B, A)):
                    l = math.dist(p, q)
                    r = tuple((b_ - a_) / l for a_, b_ in zip(p, q))
                    self.stone((p, r, (0, 0, 1), (r[1], -r[0], 0)), [(0, 0), (l, 0), (l, low), (0, low)], 0, -.03, paint(), bevel=.012)
                    v = tuple(D[i] - (p[i] + (0, 0, low)[i]) for i in range(3))
                    along = sum(a_ * b_ for a_, b_ in zip(v, r))
                    u = tuple(v[i] - along * r[i] for i in range(3))
                    high = math.sqrt(sum(c * c for c in u))
                    u = tuple(c / high for c in u)
                    n_ = r[1] * u[2] - r[2] * u[1], r[2] * u[0] - r[0] * u[2], r[0] * u[1] - r[1] * u[0]
                    self.stone(((p[0], p[1], p[2] + low), r, u, n_), [(0, 0), (l, 0), (along, high)], 0, -.03, paint(), bevel=.014)

    def deck(self):
        """the way: our cobblestone, its rows across. A row of points every half metre; its ends dip into the land"""
        n, m, w = max(8, round(self.length / .5)), 4, self.clear / 2 + .03
        X = [-self.L - .9, -self.L - .55] + [mix(-self.L - .3, self.L + .3, i / n) for i in range(n + 1)] + [self.L + .55, self.L + .9]
        P, W, T = [], [], []
        for i, x in enumerate(X):
            for k in range(m + 1):
                y = mix(-w, w, k / m)
                end = (-.16 if i in (0, len(X) - 1) else 0)
                P.append((x, y, self.way(x) + .025 + .02 * (1 - (y / w) ** 2) + end + (.006 * cloud(x * .9, y * .9, 0, 5) if 1 < i < len(X) - 2 else 0)))
                W.append((y, x))
        for i in range(len(X) - 1):
            for k in range(m):
                a, b, c, d = i * (m + 1) + k, (i + 1) * (m + 1) + k, (i + 1) * (m + 1) + k + 1, i * (m + 1) + k + 1
                T += [(a, b, c), (a, c, d)]

        def look(p, _):
            e = ease(w - .5, w - .02, abs(p[1]))
            g = self.moss * e * (.6 + .6 * cloud(p[0] * .7, p[1], 0, 9))
            k = 1 - .22 * e
            m_ = max(0.0, min(.62, g))
            return k, k, k, 0.0, 0.0, m_, 1 - m_
        self.m.add(P, T, W, look)

    def ends(self):
        """its two ends, under the way: mostly they are in the land. Where there is none, one looked into the hollow between the walls"""
        n = max(3, round((self.way(self.L) - .1 - self.ground) / .42))
        for s in (-1, 1):
            f = ((s * self.L, 0, 0), (0, s, 0), (0, 0, 1), (s, 0, 0))
            for k in range(n):
                self._row(f, -self.half, self.half, mix(self.ground, self.way(self.L) - .1, k / n), mix(self.ground, self.way(self.L) - .1, (k + 1) / n), .95)

    def make(self):
        for part in (self.walls, self.rings, self.barrels, self.parapets, self.pillars, self.noses, self.ends, self.deck):
            part()
        return self.m

    # ---- what is solid: few big faces
    def solid(self):
        """[(three points, 'road' or 'stone')]: the way, parapets with their coping, walls, the undersides of the arches, pillars"""
        T, w, h = [], self.clear / 2, self.half + .02

        def four(a, b, c, d, kind):
            T.extend((((a, b, c), kind), ((a, c, d), kind)))
        n = max(8, round(self.length / 1.0))
        X = [mix(-self.L - .55, self.L + .55, i / n) for i in range(n + 1)]
        for a, b in zip(X, X[1:]):
            four((a, -w, self.way(a) + .04), (b, -w, self.way(b) + .04), (b, w, self.way(b) + .04), (a, w, self.way(a) + .04), 'road')
        edge = sorted({mix(-self.L, self.L, i / n) for i in range(n + 1)} | {a['x'] + s * a['s'] / 2 for a in self.arch for s in (-1, 1)})
        low = lambda x, at: max([self.ground] + [a['z'] + math.sqrt(max(0, a['r'] ** 2 - (x - a['x']) ** 2)) for a in self.arch if abs(at - a['x']) < a['s'] / 2])
        for a, b in zip(edge, edge[1:]):
            m = (a + b) / 2
            for s in (1, -1):
                y, i = s * h, s * w
                up = lambda x: self.top(x) + self.coping
                P = [(a, y, low(a, m)), (b, y, low(b, m)), (b, y, up(b)), (a, y, up(a))]
                four(*(P if s < 0 else P[::-1]), 'stone')
                P = [(a, i, self.way(a)), (b, i, self.way(b)), (b, i, up(b)), (a, i, up(a))]
                four(*(P if s > 0 else P[::-1]), 'stone')
                P = [(a, i, up(a)), (b, i, up(b)), (b, y, up(b)), (a, y, up(a))]
                four(*(P if s > 0 else P[::-1]), 'stone')
            if low(m, m) > self.ground:
                four((a, -h, low(a, m)), (a, h, low(a, m)), (b, h, low(b, m)), (b, -h, low(b, m)), 'stone')
        for a in self.arch:
            for s in (-1, 1):
                x = a['x'] + s * a['s'] / 2
                P = [(x, -h, self.ground), (x, h, self.ground), (x, h, self.spring), (x, -h, self.spring)]
                four(*(P if s < 0 else P[::-1]), 'stone')
        for sx in (-1, 1):
            for sy in (-1, 1):
                x, y, c, z = sx * self.L, sy * (self.half - self.thick / 2), self.pillar / 2, self.top(self.L) + self.coping + self.pillar_up + .15
                q = [(x - c, y - c), (x + c, y - c), (x + c, y + c), (x - c, y + c)]
                for i in range(4):
                    a, b = q[i], q[(i + 1) % 4]
                    four((*a, -1), (*b, -1), (*b, z), (*a, z), 'stone')
                four(*[(*a, z) for a in q], 'stone')
        return T


BROWN = ((1.0, .95, .86), (1.0, .95, .86), (1.04, .95, .78), (.90, .87, .82), (.80, .77, .71), (.97, .88, .72), (1.10, 1.05, .97))
GREY = ((.92, .94, .96), (.92, .94, .96), (.98, .97, .94), (.80, .82, .85), (1.06, 1.06, 1.04), (.86, .85, .81))
OLD = ((.90, .88, .80), (.98, .91, .76), (.78, .78, .74), (.84, .76, .62), (.92, .92, .86))
DESIGNS = {
    'A': dict(span=9.0, rise=2.25, clear=2.8, thick=.40, hump=.85, length=20.0, parapet=.60, coping=.21, ring=.60, wedge=.36, pillar=.78, course=(.27, .46), block=(1.15, 2.6), tints=BROWN, bright=(.70, 1.0), seed=11, moss=.40, split=.16, joint=.006, out=.012, loose=.010, bulge=.024),
    'B': dict(span=5.0, rise=2.45, clear=2.6, thick=.36, hump=1.35, length=13.0, parapet=.46, coping=.17, ring=.44, wedge=.21, pillar=.52, pillar_up=.10, course=(.14, .25), block=(1.0, 2.8), tints=OLD, bright=(.62, .92), seed=23, moss=.72, joint=.008, out=.020, loose=.014, step=.16, gap=.020,
              bulge=.022, proud=.028, ragged=.22, cover=.12, split=.06, deep=.7),
    'C': dict(arches=3, span=8.4, side=7.4, rise=2.35, between=1.6, clear=3.2, thick=.42, hump=.75, length=37.0, parapet=.66, coping=.20, ring=.58, wedge=.40, pillar=.86, pillar_up=.30, course=(.30, .42), block=(1.4, 2.6), tints=GREY, bright=(.74, .98), seed=37, moss=.30, joint=.006, step=.30,
              out=.010, loose=.006, bulge=.017, proud=.05, ragged=.06, string=.17, nose=.95, split=.05, deep=1.0),
}
NAMES = {'A': 'Low stone bridge', 'B': 'Old footbridge', 'C': 'Three arches'}
