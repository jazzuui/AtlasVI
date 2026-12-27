r"""make_list.py <list.txt> <out.bin> [arch.tsv]: makes a list of the game's things for AtlasVI's library (Building Kit\Assets) out of plain text.
The text, UTF-8:
    ; a note
    [Beach > Straw huts]          a group (at most 23 letters) and a kind in it (at most 27 letters, both plain ASCII)
    0x0123456789ABCDEF  a note    one thing: its 64-bit number (column name_word of arch.tsv), and what you like behind it
The sizes come from arch.tsv (openrage-cli catalogue archetypes); numbers it does not know are named and left out.
The .bin (little endian): "THG1", u32 groups, u32 kinds, u32 things; groups: 24 bytes of name each; kinds: 28 bytes of name, u32 group, u32 first thing, u32 how many;
things: u64 number, 3 floats lowest corner, 3 floats highest corner (metres, round the model's own middle point). Numbers only, nothing of a model itself."""
import re, struct, sys
from pathlib import Path
G, K, bad = [], [], []
for n, l in enumerate(open(sys.argv[1], encoding='utf-8-sig'), 1):
    l = l.strip()
    if not l or l[0] == ';': continue
    m = re.fullmatch(r'\[\s*(.+?)\s*>\s*(.+?)\s*\]', l)
    if m:
        g, k = m[1], m[2]
        if len(g) > 23 or len(k) > 27 or not (g + k).isascii(): sys.exit('line %d: name too long, or not plain letters' % n)
        if g not in G: G.append(g)
        cur = next((x for x in K if x[0] == k), None)
        if not cur: cur = (k, G.index(g), []); K.append(cur)
        continue
    m = re.match(r'(?:0x)?([0-9A-Fa-f]{16})\b', l)
    if not m or not K: sys.exit('line %d: not understood: %s' % (n, l))
    if int(m[1], 16) not in cur[2]: cur[2].append(int(m[1], 16))
arch = sys.argv[3] if len(sys.argv) > 3 else next(iter(sorted(Path(__file__).resolve().parents[2].glob('maps/*/lists/arch.tsv'))), None) or sys.exit('Which arch.tsv? Give it as the third word.')
want = {w for k in K for w in k[2]}; box = {}
for i, l in enumerate(open(arch, encoding='utf-8', errors='replace')):
    if not i: continue
    v = l.split('\t', 8); w = int(v[1], 16)
    if w in want and w not in box: box[w] = [float(x) for x in v[6].split(',')] + [float(x) for x in v[7].split(',')]
rows, kinds = [], []
for k, g, ws in K:
    a = [w for w in ws if w in box]; bad += [w for w in ws if w not in box]
    if a: kinds.append((k, g, len(rows), len(a))); rows += a
if not rows: sys.exit('nothing in it')
with open(sys.argv[2], 'wb') as o:
    o.write(b'THG1' + struct.pack('<III', len(G), len(kinds), len(rows)) + b''.join(g.encode().ljust(24, b'\0') for g in G) + b''.join(k.encode().ljust(28, b'\0') + struct.pack('<III', g, f, c) for k, g, f, c in kinds) + b''.join(struct.pack('<Q6f', w, *box[w]) for w in rows))
print(len(rows), 'things of', len(kinds), 'kinds in', len(G), 'groups'); print(*('not in the game\'s list: 0x%016X' % w for w in bad), sep='\n')
