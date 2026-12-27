"""map_picture.py <map folder> [picture]: draws picture.jpg for a map out of its own heights (map.ini): sea, beaches, grassy land with light from the north-west.
The picture has the shape of the launcher's card, with sea all round the land; the land sits a little up and left, so that nothing is cut off at the edges."""
import sys, os, array, struct, zlib, math
from PIL import Image, ImageFilter, ImageChops
d = sys.argv[1]; v = dict(l.strip().split('=', 1) for l in open(os.path.join(d, 'map.ini'), encoding='utf-8-sig') if '=' in l and l[0] != ';'); w, h = int(v['width']), int(v['height']); q = os.path.join(d, v['heights']); k = 8; n, m = w // k, h // k
rows = []
with open(q, 'rb') as f:
    for y in range(m): f.seek(4 * w * (y * k + k // 2)); a = array.array('f'); a.frombytes(f.read(4 * w)); rows.append(a[k // 2::k])
o = bytearray()
def mix(a, b, t): return [a[i] + (b[i] - a[i]) * t for i in range(3)]
for y in range(m - 1, -1, -1):
    r, u = rows[y], rows[min(m - 1, y + 1)]
    for x in range(n):
        z = r[x]
        if z <= 0:
            t = min(1, -z / 34); c = mix((92, 226, 214), (20, 120, 160), min(1, t * 2)) if t < .5 else mix((20, 120, 160), (18, 62, 116), t * 2 - 1); s = 1
        else:
            c = mix((252, 226, 172), (236, 204, 142), z / 3) if z < 3 else mix((122, 172, 82), (56, 112, 62), min(1, (z - 3) / 90)) if z < 93 else mix((56, 112, 62), (120, 104, 96), min(1, (z - 93) / 260)); s = max(.55, min(1.4, 1 + ((z - r[max(0, x - 1)]) - (u[x] - z)) / k * 1.5))
        o += bytes(max(0, min(255, int(i * s))) for i in c)
im = Image.frombytes('RGB', (n, m), bytes(o)); im = im.resize((n // 2, m // 2), Image.LANCZOS)
land = Image.frombytes('L', (n, m), bytes(255 if z > 0 else 0 for y in range(m - 1, -1, -1) for z in rows[y])).resize((n // 2, m // 2), Image.BOX).point(lambda v: 255 if v > 100 else 0); x0, y0, x1, y1 = land.getbbox() or (0, 0, n // 2, m // 2)
SHAPE = 1.45; cw = max((x1 - x0) * 1.17, (y1 - y0) * 1.22 * SHAPE); ch = cw / SHAPE; cw, ch = round(cw), round(ch); ox, oy = round((cw - (x1 - x0)) * .44) - x0, round((ch - (y1 - y0)) * .40) - y0 # where the drawn part goes
deep = (18, 62, 116); out = Image.new('RGB', (cw, ch), deep); out.paste(im, (ox, oy)); F = 90 # beyond the drawn part the sea fades into the deep
def edge(strip, size, at, turn): # a border row, drawn on and fading out
    wide = strip.resize(size).filter(ImageFilter.GaussianBlur(14)); fade = Image.linear_gradient('L').rotate(turn).resize(size); out.paste(Image.composite(Image.new('RGB', size, deep), wide, fade), at)
if oy + im.height < ch: edge(im.crop((0, im.height - 1, im.width, im.height)), (im.width, F), (ox, oy + im.height), 0)
if oy > 0: edge(im.crop((0, 0, im.width, 1)), (im.width, F), (ox, oy - F), 180)
if ox + im.width < cw: edge(im.crop((im.width - 1, 0, im.width, im.height)), (F, im.height), (ox + im.width, oy), 90)
if ox > 0: edge(im.crop((0, 0, 1, im.height)), (F, im.height), (ox - F, oy), 270)
out.save(sys.argv[2] if len(sys.argv) > 2 else os.path.join(d, 'picture.jpg'), quality=92); print(out.size, 'land', x0 + ox, y0 + oy, x1 + ox, y1 + oy)
