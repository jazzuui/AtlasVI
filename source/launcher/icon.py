"""icon.py: AtlasVI's icon, drawn here: a peak that is also the A of the name, standing in a lagoon with its mirror image, once for each look.
-> atlas.ico, atlas_sunset.ico, atlas_neon.ico, and plugin\\logo.inl for the editor's bar. The three .ico files are alike in every size, so the launcher can put one in another's place in its own file"""
import io, math, struct, zlib
from PIL import Image, ImageDraw, ImageFilter
N = 1024; SEA = 700; SIZES = [16, 24, 32, 48, 64, 128, 256]
LOOKS = {
    'atlas': dict(sky=((13, 28, 48), (18, 74, 104)), glow=(44, 150, 160), peak=(250, 240, 217), shade=(214, 196, 160), door=(20, 62, 92), sea=((46, 206, 194), (10, 92, 122)), mirror=(236, 250, 236), edge=(206, 250, 240)),
    'atlas_sunset': dict(sky=((48, 20, 72), (150, 52, 96)), glow=(255, 138, 92), peak=(255, 243, 226), shade=(244, 192, 158), door=(96, 32, 84), sea=((255, 158, 98), (134, 40, 96)), mirror=(255, 240, 220), edge=(255, 230, 196)),
    'atlas_neon': dict(sky=((22, 24, 78), (52, 32, 124)), glow=(214, 70, 190), peak=(244, 250, 255), shade=(176, 192, 240), door=(38, 24, 98), sea=((255, 112, 190), (48, 36, 140)), mirror=(255, 236, 250), edge=(255, 214, 238))}
def grade(top, low, h, a=0, b=None): # a soft change of colour from top to bottom
    b = b or h; o = Image.new('RGB', (1, h)); [o.putpixel((0, y), tuple(int(top[i] + (low[i] - top[i]) * min(1, max(0, (y - a) / max(1, b - a)))) for i in range(3))) for y in range(h)]; return o.resize((N, h))
def wave(y, k, turn): return [(x, y + k * math.sin(x / N * 2 * math.pi * 1.5 + turn)) for x in range(0, N + 8, 8)]
def draw(c):
    o = Image.new('RGB', (N, N)); o.paste(grade(*c['sky'], N, 0, SEA), (0, 0))
    g = Image.new('L', (N, N), 0); ImageDraw.Draw(g).ellipse((212, 330, 812, 930), fill=150); o.paste(c['glow'], (0, 0), g.filter(ImageFilter.GaussianBlur(110))); d = ImageDraw.Draw(o)
    top = (512, 150); left, right = (150, SEA + 60), (874, SEA + 60)
    d.polygon([top, right, left], fill=c['peak']); d.polygon([top, right, (660, SEA + 60), (556, 420)], fill=c['shade']) # the side in the shade
    d.polygon([(512, 432), (640, SEA + 60), (384, SEA + 60)], fill=c['door']) # the opening of the A
    water = Image.new('L', (N, N), 0); ImageDraw.Draw(water).polygon(wave(SEA, 20, .4) + [(N, N), (0, N)], fill=255); o.paste(grade(*c['sea'], N, SEA, N), (0, 0), water)
    back = Image.new('L', (N, N), 0); ImageDraw.Draw(back).polygon([(230, SEA), (794, SEA), (512, 960)], fill=70); ImageDraw.Draw(back).polygon([(420, SEA), (604, SEA), (512, 830)], fill=0); o.paste(c['mirror'], (0, 0), Image.composite(back.filter(ImageFilter.GaussianBlur(9)), Image.new('L', (N, N), 0), water))
    d = ImageDraw.Draw(o); d.line(wave(SEA, 20, .4), fill=c['edge'], width=20, joint='curve')
    m = Image.new('L', (N, N), 0); ImageDraw.Draw(m).rounded_rectangle((16, 16, N - 16, N - 16), 230, fill=255); f = Image.new('RGBA', (N, N)); f.paste(o, (0, 0), m); return f
def png(i): b = io.BytesIO(); i.save(b, 'PNG'); return b.getvalue()
def filled(b, size): # a PNG of exactly this size: an empty note of its own kind goes in before the end
    k = size - len(b) - 12; assert k >= 0; d = b'paDd' + bytes(k); return b[:-12] + struct.pack('>I', k) + d + struct.pack('>I', zlib.crc32(d)) + b[-12:]
full = {n: draw(c) for n, c in LOOKS.items()}; made = {n: [png(f.resize((q, q), Image.LANCZOS)) for q in SIZES] for n, f in full.items()}; room = [max(len(made[n][i]) for n in made) + 12 for i in range(len(SIZES))]
for n, p in made.items():
    at = 6 + 16 * len(SIZES); head = struct.pack('<HHH', 0, 1, len(SIZES))
    for q, r in zip(SIZES, room): head += struct.pack('<BBBBHHII', q % 256, q % 256, 0, 0, 1, 32, r, at); at += r
    open(n + '.ico', 'wb').write(head + b''.join(filled(b, r) for b, r in zip(p, room)))
with open('../plugin/logo.inl', 'w', newline='\n') as o: # as the overlay takes it
    o.write('// logo.inl: made by launcher\\icon.py: the little picture beside the name, 64 x 64, for each of the three looks\nconstexpr uint32_t kLogo[3][64 * 64] = {\n')
    for f in full.values(): v = [r | g << 8 | b << 16 | a << 24 for r, g, b, a in f.resize((64, 64), Image.LANCZOS).getdata()]; o.write('{\n' + '\n'.join(','.join('0x%X' % k for k in v[i:i + 32]) + ',' for i in range(0, 4096, 32)) + '\n},\n')
    o.write('};\n')
