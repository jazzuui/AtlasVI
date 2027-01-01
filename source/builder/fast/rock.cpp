// rock.cpp: rock on finished pieces of ground (what ground_grid, and ground_shade, made). The rule itself is in rock.hpp: AtlasVI's editor asks the same functions while land is being raised.
#define NOMINMAX
#include <cstring>
#include "rock.hpp"
#include "stone.hpp"
using namespace std;

namespace {
struct Block { const float* H; const uint8_t* hand; int w, h, x0, y0; double steep; int own, step; const float* before = nullptr; int hx = 0, hy = 0, hw = 0, hh = 0; // the block's heights and what was painted by hand (two numbers: which rock, how much; nullptr: nothing), one a metre, the first at x0, y0 of the world. before: the land the map began with, if it had any (as H). hw: hand has a window of its own
    float up(int x, int y) const { return H[(size_t)min(h - 1, max(0, y - y0)) * w + min(w - 1, max(0, x - x0))]; }
    rock::Shown at(int x, int y, float* rises) const
    {
        const int e = rock::reach(step); const double a = (double)up(x + e, y) - up(x - e, y), c = (double)up(x, y + e) - up(x, y - e); int s = rock::by_itself(a, c, step, steep); if (before && s) { const size_t q = (size_t)min(h - 1, max(0, y - y0)) * w + min(w - 1, max(0, x - x0)); s = rock::where_moved(s, (double)H[q] - before[q]); } rises[0] = (float)a, rises[1] = (float)c; if (!hand) return {(uint8_t)own, (uint8_t)s};
        if (hw) { const int i = x - hx, j = y - hy; if (i < 0 || j < 0 || i >= hw || j >= hh) return {(uint8_t)own, (uint8_t)s}; const uint8_t* p = hand + 2 * ((size_t)j * hw + i); return rock::shown(s, own, p[0], p[1]); }
        const uint8_t* p = hand + 2 * ((size_t)min(h - 1, max(0, y - y0)) * w + min(w - 1, max(0, x - x0))); return rock::shown(s, own, p[0], p[1]);
    }
};
bool places(const uint8_t* points, int n, const int* off, vector<float>& xyz)
{
    int code; memcpy(&code, points + 108, 4); if (code < 0 || code > 2) return false; static const int AXES[3][3] = {{2, 1, 0}, {2, 0, 1}, {0, 1, 2}}; const int* ax = AXES[code];
    float low[3], unit[3]; memcpy(low, points + 96, 12); memcpy(unit, points + 112, 12); xyz.resize(3 * (size_t)n);
    for (size_t i = 0; i < (size_t)n; i++) { uint64_t q; memcpy(&q, points + off[0] + 8 * i, 8); xyz[3 * i + ax[0]] = low[0] + (float)(q >> 8 & 0xFFFFFF) * unit[0]; xyz[3 * i + ax[1]] = low[1] + (float)((q & 0xFF) | (q >> 32 & 0xFFFF) << 8) * unit[1]; xyz[3 * i + ax[2]] = low[2] + (float)(q >> 48) * unit[2]; }
    return true;
}
}

// A piece with its middle at x y and its points step metres apart. points, n, off: as ground_grid left them, bytes: of them; index, index_bytes: its triangles. layout: which layout each ground reads; lit: does the light of a point count for the grounds; small: how much of the pictures' repeats this size of piece shows.
// out: for the ground and then for each rock its points and its triangles, one behind the other. parts: five numbers a rock: its kind, the two grounds that stay, the two that are rock.
// Returns how many rocks there are (0: the piece stays as it is), or less than 0
static int cut(const Block& b, double z, const uint8_t* points, int n, const int* off, int64_t bytes, const uint8_t* index, int64_t index_bytes, double x, double y, int lit, double small, const int* layout, uint8_t* out, int64_t cap, int* parts)
{
    const int step = b.step; vector<float> xyz, rises(2 * (size_t)n); vector<rock::Shown> shown(n); if (!places(points, n, off, xyz)) return -1; for (size_t i = 0; i < (size_t)n; i++) xyz[3 * i + 2] += (float)z; // the pictures count from the sea, wherever the piece hangs
    bool any = false; for (size_t i = 0; i < (size_t)n; i++) { const int X = (int)lround(x + xyz[3 * i]), Y = (int)lround(y + xyz[3 * i + 1]); shown[i] = b.at(X, Y, &rises[2 * i]); any |= shown[i].much > 0; } if (!any) return 0;
    uint32_t head[3]; memcpy(head, index, 12); const uint32_t groups = head[0] & 0x7FFFFFFF, nt = head[1], nr = head[2]; const uint8_t *table = index + 12, *tris = table + 16 * (size_t)groups, *refs = tris + 4 * (size_t)nt; if (12 + 16 * (int64_t)groups + 4 * (int64_t)nt + 2 * (int64_t)nr > index_bytes) return -2;
    vector<uint16_t> c(3 * (size_t)nt), r(nr); memcpy(r.data(), refs, 2 * (size_t)nr); vector<uint32_t> t(nt); memcpy(t.data(), tris, 4 * (size_t)nt);
    for (size_t i = 0; i < nt; i++) { uint32_t first; memcpy(&first, table + 16 * (size_t)(t[i] >> 21) + 4, 4); for (int e = 0; e < 3; e++) c[3 * i + e] = r[(first & 0xFFFF) + (t[i] >> 7 * e & 127)]; }
    const auto list = [&](int k) { return points + off[k]; }; vector<uint32_t> light(n), mix(n); vector<float> near_(2 * (size_t)n), wide(2 * (size_t)n); memcpy(light.data(), list(3), 4 * (size_t)n); memcpy(mix.data(), list(4), 4 * (size_t)n); memcpy(near_.data(), list(6), 8 * (size_t)n); memcpy(wide.data(), list(7), 8 * (size_t)n);
    const rock::Ground own_{n, xyz.data(), x, y, step, {light.data(), mix.data(), near_.data(), wide.data()}, shown.data(), rises.data(), (int)nt, c.data()}; static thread_local rock::Margin margin; const rock::Ground& g = margin.round(own_, rock::steps_round(step), [&](int X, int Y) { return b.up(X, Y); }, [&](int X, int Y, float* r_) { return b.at(X, Y, r_); }); vector<uint8_t> of((size_t)g.triangles); const uint32_t kinds = rock::sort_out(own_, of.data()); rock::sort_out(g, of.data()); int count = 0; for (int k = 0; k < rock::kKinds; k++) count += kinds >> k & 1;
    if ((bytes + index_bytes) * (count + 1) > cap) return -3; int l[4]; memcpy(l, layout, sizeof l); uint8_t* o = out;
    const auto put = [&](int kind) { memcpy(o + bytes, index, (size_t)index_bytes); uint8_t* q = o + bytes + (tris - index); for (size_t i = 0; i < nt; i++) if (of[i] != kind) { const uint32_t v = rock::hidden(t[i]); memcpy(q + 4 * i, &v, 4); } o += bytes + index_bytes; };
    memcpy(o, points, (size_t)bytes); put(0);
    for (int k = 0; k < rock::kKinds; k++) if (kinds >> k & 1) {
        rock::Part p; p.kind = k; rock::fill(g, of.data(), l, lit != 0, small, p); memcpy(o, points, (size_t)bytes); memcpy(o + off[3], p.light.data(), 4 * (size_t)n); memcpy(o + off[4], p.mix.data(), 4 * (size_t)n); memcpy(o + off[6], p.near_.data(), 8 * (size_t)n); memcpy(o + off[7], p.wide.data(), 8 * (size_t)n); put(k + 1);
        *parts++ = k, *parts++ = p.keep[0], *parts++ = p.keep[1], *parts++ = p.rocks[0], *parts++ = p.rocks[1];
    }
    return count;
}
extern "C" __declspec(dllexport) int ground_rock(const uint8_t* points, int n, const int* off, int64_t bytes, const uint8_t* index, int64_t index_bytes, double x, double y, const float* H, const uint8_t* hand, int w, int h, int x0, int y0, double steep, int own, int step, int lit, double small, const int* layout, uint8_t* out, int64_t cap, int* parts)
{
    return cut({H, hand, w, h, x0, y0, steep, own, step}, 0, points, n, off, bytes, index, index_bytes, x, y, lit, small, layout, out, cap, parts);
}
// Where the solid ground of a block is rock, for feet and tires: the fourth number of its paint (255 by itself) becomes kStone there. Asked where solids() looks, in the middle of its squares of 2, 4 and 8 metres. squares: the west and south end of each of its squares of 256 metres
extern "C" __declspec(dllexport) void rock_under(const float* H, const uint8_t* hand, int w, int h, int x0, int y0, double steep, int own, const int* squares, int count, uint8_t* W)
{
    const Block b{H, hand, w, h, x0, y0, steep, own, 2}; float r[2]; for (int k = 0; k < count; k++) for (const int s : {2, 4, 8}) for (int j = s / 2; j < 256; j += s) for (int i = s / 2; i < 256; i += s) {
        const int x = squares[2 * k] + i, y = squares[2 * k + 1] + j; if (b.at(x, y, r).much > 127) W[4 * ((size_t)min(h - 1, max(0, y - y0)) * w + min(w - 1, max(0, x - x0))) + 3] = kStone; }
}
// The same for a map with land of its own. before: that land, as H; z: how high the piece hangs; hand: only a window of hw x hh metres from hx, hy on
extern "C" __declspec(dllexport) int ground_rock_on(const uint8_t* points, int n, const int* off, int64_t bytes, const uint8_t* index, int64_t index_bytes, double x, double y, double z, const float* H, const float* before, int w, int h, int x0, int y0, const uint8_t* hand, int hx, int hy, int hw, int hh, double steep, int own, int step, int lit, double small, const int* layout, uint8_t* out, int64_t cap, int* parts)
{
    return cut({H, hand, w, h, x0, y0, steep, own, step, before, hx, hy, hw, hh}, z, points, n, off, bytes, index, index_bytes, x, y, lit, small, layout, out, cap, parts);
}
