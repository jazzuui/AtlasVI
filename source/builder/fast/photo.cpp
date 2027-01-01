// photo.cpp: the small pictures of the Library's things, drawn without the game. It unpacks the pictures things are painted with, draws the parts of a model into an image and packs that as a JPEG
#define NOMINMAX
#include <windows.h>
#include <wincodec.h>
#include <cstdint>
#include <cstring>
#include <cmath>
#include <vector>
#include <algorithm>
#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "oleaut32.lib")
#pragma comment(lib, "windowscodecs.lib")
using namespace std;

// ---- the pictures of the game: blocks of 4 x 4 dots (BC1, BC3, BC4, BC5, BC7) or plain dots
struct Dot { uint8_t r, g, b, a; };
static void colours(const uint8_t* q, Dot* o, bool four)
{
    const uint32_t a = q[0] | q[1] << 8, b = q[2] | q[3] << 8; uint32_t w; memcpy(&w, q + 4, 4); int c[4][4];
    const auto open = [](uint32_t v, int* t) { const int r = v >> 11, g = v >> 5 & 63, x = v & 31; t[0] = r << 3 | r >> 2; t[1] = g << 2 | g >> 4; t[2] = x << 3 | x >> 2; t[3] = 255; };
    open(a, c[0]); open(b, c[1]); for (int k = 0; k < 4; ++k) { if (a > b || four) { c[2][k] = (2 * c[0][k] + c[1][k]) / 3; c[3][k] = (c[0][k] + 2 * c[1][k]) / 3; } else { c[2][k] = (c[0][k] + c[1][k]) / 2; c[3][k] = 0; } }
    for (int i = 0; i < 16; ++i, w >>= 2) { const int* t = c[w & 3]; o[i] = {static_cast<uint8_t>(t[0]), static_cast<uint8_t>(t[1]), static_cast<uint8_t>(t[2]), static_cast<uint8_t>(t[3])}; }
}
static void one_number(const uint8_t* q, uint8_t* o) // eight bytes: one number for each of the 16 dots
{
    int c[8] = {q[0], q[1]}; for (int k = 1; k < 7; ++k) if (c[0] > c[1]) c[k + 1] = ((7 - k) * c[0] + k * c[1]) / 7; else c[k + 1] = k < 5 ? ((5 - k) * c[0] + k * c[1]) / 5 : k == 5 ? 0 : 255;
    uint64_t w = 0; memcpy(&w, q + 2, 6); for (int i = 0; i < 16; ++i, w >>= 3) o[i] = static_cast<uint8_t>(c[w & 7]);
}
// BC7: which of two or three groups of colours each of the 16 dots belongs to, and the dot of a group whose number is one bit shorter
static const uint16_t kTwo[64] = {0xCCCC, 0x8888, 0xEEEE, 0xECC8, 0xC880, 0xFEEC, 0xFEC8, 0xEC80, 0xC800, 0xFFEC, 0xFE80, 0xE800, 0xFFE8, 0xFF00, 0xFFF0, 0xF000, 0xF710, 0x008E, 0x7100, 0x08CE, 0x008C, 0x7310, 0x3100, 0x8CCE, 0x088C, 0x3110, 0x6666, 0x366C, 0x17E8, 0x0FF0, 0x718E, 0x399C,
    0xAAAA, 0xF0F0, 0x5A5A, 0x33CC, 0x3C3C, 0x55AA, 0x9696, 0xA55A, 0x73CE, 0x13C8, 0x324C, 0x3BDC, 0x6996, 0xC33C, 0x9966, 0x0660, 0x0272, 0x04E4, 0x4E40, 0x2720, 0xC936, 0x936C, 0x39C6, 0x639C, 0x9336, 0x9CC6, 0x817E, 0xE718, 0xCCF0, 0x0FCC, 0x7744, 0xEE22};
static const uint8_t kTwoAt[64] = {15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 2, 8, 2, 2, 8, 8, 15, 2, 8, 2, 2, 8, 8, 2, 2, 15, 15, 6, 8, 2, 8, 15, 15, 2, 8, 2, 2, 2, 15, 15, 6, 6, 2, 6, 8, 15, 15, 2, 2, 15, 15, 15, 15, 15, 2, 2, 15};
static const char* const kThree[64] = {"0011001102212222", "0001001122112221", "0000200122112211", "0222002200110111", "0000000011221122", "0011001100220022", "0022002211111111", "0011001122112211", "0000000011112222", "0000111111112222", "0000111122222222", "0012001200120012", "0112011201120112", "0122012201220122", "0011011211221222", "0011200122002220",
    "0001001101121122", "0111001120012200", "0000112211221122", "0022002200221111", "0111011102220222", "0001000122212221", "0000001101220122", "0000110022102210", "0122012200110000", "0012001211222222", "0110122112210110", "0000011012211221", "0022110211020022", "0110011020022222", "0011012201220011", "0000200022112221",
    "0000000211221222", "0222002200120011", "0011001200220222", "0120012001200120", "0000111122220000", "0120120120120120", "0120201212010120", "0011220011220011", "0011112222000011", "0101010122222222", "0000000021212121", "0022112200221122", "0022001100220011", "0220122102201221", "0101222222220101", "0000212121212121",
    "0101010101012222", "0222011102220111", "0002111200021112", "0000211221122112", "0222011101110222", "0002111211120002", "0110011001102222", "0000000021122112", "0110011022222222", "0022001100110022", "0022112211220022", "0000000000002112", "0002000100020001", "0222122202221222", "0101222222222222", "0111201122012220"};
static const uint8_t kThreeAt[2][64] = {{3, 3, 15, 15, 8, 3, 15, 15, 8, 8, 6, 6, 6, 5, 3, 3, 3, 3, 8, 15, 3, 3, 6, 10, 5, 8, 8, 6, 8, 5, 15, 15, 8, 15, 3, 5, 6, 10, 8, 15, 15, 3, 15, 5, 15, 15, 15, 15, 3, 15, 5, 5, 5, 8, 5, 10, 5, 10, 8, 13, 15, 12, 3, 3},
    {15, 8, 8, 3, 15, 15, 3, 8, 15, 15, 15, 15, 15, 15, 15, 8, 15, 8, 15, 3, 15, 8, 15, 8, 3, 15, 6, 10, 15, 15, 10, 8, 15, 3, 15, 10, 10, 8, 9, 10, 6, 15, 8, 15, 3, 6, 6, 8, 15, 3, 15, 15, 15, 15, 15, 15, 15, 15, 15, 15, 3, 15, 15, 8}};
static const uint8_t kWay[8][10] = {{3, 4, 0, 0, 4, 0, 1, 0, 3, 0}, {2, 6, 0, 0, 6, 0, 0, 1, 3, 0}, {3, 6, 0, 0, 5, 0, 0, 0, 2, 0}, {2, 6, 0, 0, 7, 0, 1, 0, 2, 0}, {1, 0, 2, 1, 5, 6, 0, 0, 2, 3}, {1, 0, 2, 0, 7, 8, 0, 0, 2, 2}, {1, 0, 0, 0, 7, 7, 1, 0, 4, 0}, {2, 6, 0, 0, 5, 5, 1, 0, 2, 0}}; // groups, bits: which split, turn, choice, colour, alpha, own last bit, shared last bit, number, second number
static const uint8_t kMix[3][16] = {{0, 21, 43, 64}, {0, 9, 18, 27, 37, 46, 55, 64}, {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64}};
static void seven(const uint8_t* q, Dot* o)
{
    uint64_t lo, hi; memcpy(&lo, q, 8); memcpy(&hi, q + 8, 8); int at = 0;
    const auto take = [&](int n) { uint32_t v = 0; if (n) { v = static_cast<uint32_t>(at < 64 ? lo >> at | (at ? hi << (64 - at) : 0) : hi >> (at - 64)) & ((1u << n) - 1); at += n; } return v; };
    int way = 0; while (way < 8 && !(q[0] >> way & 1)) ++way; if (way == 8) { memset(o, 0, 16 * sizeof(Dot)); return; } at = way + 1;
    const uint8_t* k = kWay[way]; const int groups = k[0], split = take(k[1]), turn = take(k[2]), choice = take(k[3]); int e[6][4];
    for (int c = 0; c < 3; ++c) for (int i = 0; i < 2 * groups; ++i) e[i][c] = take(k[4]);
    for (int i = 0; i < 2 * groups; ++i) e[i][3] = k[5] ? take(k[5]) : 255;
    int own[6]{}; const bool last = k[6] || k[7]; if (k[6]) for (int i = 0; i < 2 * groups; ++i) own[i] = take(1); if (k[7]) for (int i = 0; i < groups; ++i) own[2 * i] = own[2 * i + 1] = take(1);
    for (int i = 0; i < 2 * groups; ++i) for (int c = 0; c < 4; ++c) { int n = c < 3 ? k[4] : k[5]; if (!n) continue; int v = e[i][c]; if (last) { v = v << 1 | own[i]; ++n; } v <<= 8 - n; e[i][c] = v | v >> n; }
    int group[16], one[16], two[16]; for (int i = 0; i < 16; ++i) group[i] = groups == 1 ? 0 : groups == 2 ? kTwo[split] >> i & 1 : kThree[split][i] - '0';
    const auto first = [&](int i) { return i == 0 || (groups == 2 && i == kTwoAt[split]) || (groups == 3 && (i == kThreeAt[0][split] || i == kThreeAt[1][split])); };
    for (int i = 0; i < 16; ++i) one[i] = take(k[8] - (first(i) ? 1 : 0));
    for (int i = 0; i < 16; ++i) two[i] = k[9] ? take(k[9] - (i == 0 ? 1 : 0)) : one[i];
    for (int i = 0; i < 16; ++i) {
        const int* a = e[2 * group[i]]; const int* b = e[2 * group[i] + 1]; const int colour = k[9] && choice ? two[i] : one[i], clear = k[9] && !choice ? two[i] : one[i], cb = k[9] && choice ? k[9] : k[8], ab = k[9] && !choice ? k[9] : k[8]; int v[4];
        for (int c = 0; c < 4; ++c) { const int m = c < 3 ? kMix[cb - 2][colour] : kMix[ab - 2][clear]; v[c] = ((64 - m) * a[c] + m * b[c] + 32) >> 6; } if (turn) swap(v[3], v[turn - 1]);
        o[i] = {static_cast<uint8_t>(v[0]), static_cast<uint8_t>(v[1]), static_cast<uint8_t>(v[2]), static_cast<uint8_t>(v[3])};
    }
}
// how the dots of a picture are laid out in squares of 4 KB or 64 KB: for each bit of the place, which bit of x (above 0) or y (below 0) it is; one line for each size of a dot or block (1, 2, 4, 8, 16 bytes). From Mesa's addrlib, MIT License
static const int8_t kSmall[5][12] = {{1, 2, 3, 4, -1, -2, -3, -4, -5, 5, -6, 6}, {0, 1, 2, 3, -1, -2, -3, 4, -4, 5, -5, 6}, {0, 0, 1, 2, -1, -2, -3, 3, -4, 4, -5, 5}, {0, 0, 0, 1, -1, -2, 2, 3, -3, 4, -4, 5}, {0, 0, 0, 0, -1, -2, 1, 2, -3, 3, -4, 4}};
static const int8_t kLarge[5][16] = {{1, 2, 3, -2, -1, -3, 4, -4, -5, 5, -6, 6, -7, 7, -8, 8}, {0, 1, 2, 3, -1, -2, -3, 4, -4, 5, -5, 6, -6, 7, -7, 8}, {0, 0, 1, 2, -1, -2, 3, -3, -4, 4, -5, 5, -6, 6, -7, 7}, {0, 0, 0, 1, -1, 2, 3, -2, -3, 4, -4, 5, -5, 6, -6, 7}, {0, 0, 0, 0, 1, -1, 2, -2, -3, 3, -4, 4, -5, 5, -6, 6}};
static uint32_t spread(const int8_t* t, int bits, uint32_t v, bool x) { uint32_t o = 0; for (int i = 0; i < bits; ++i) if (const int s = x ? t[i] : -t[i]; s > 0) o |= (v >> (s - 1) & 1) << i; return o; }

// one step of a picture out of the game, as red, green, blue and alpha. d: the unpacked bytes, at: where the step begins in them; kind: the format's number; tile: 4096 or 65536; across, down: its blocks; stored: blocks from one row of squares to the next; tx, ty: where it lies in its square; wide, high: its dots
extern "C" __declspec(dllexport) int photo_paint(const uint8_t* d, int64_t n, int64_t at, int kind, int tile, int across, int down, int stored, int tx, int ty, int wide, int high, uint8_t* out)
{
    const bool bc1 = kind == 71 || kind == 72, bc3 = kind == 77 || kind == 78, bc4 = kind == 80 || kind == 81, bc5 = kind == 83 || kind == 84, bc7 = kind == 98 || kind == 99, blocks = bc1 || bc3 || bc4 || bc5 || bc7, rgba = kind == 28 || kind == 29, bgra = kind == 87 || kind == 91, grey = kind == 61 || kind == 65;
    const int size = bc1 || bc4 ? 8 : bc3 || bc5 || bc7 ? 16 : rgba || bgra ? 4 : grey ? 1 : 0; if (!size || wide < 1 || high < 1) return -1; int log = 0; while (1 << log < size) ++log;
    const int half = tile == 4096 ? 6 : 8, bits = 2 * half, sw = 1 << (half - log / 2), sh = 1 << (half - (log + 1) / 2), row = max(1, stored / sw), step = blocks ? 4 : 1; const int8_t* t = tile == 4096 ? kSmall[log] : kLarge[log]; auto* o = reinterpret_cast<Dot*>(out);
    vector<uint32_t> xs(across); for (int x = 0; x < across; ++x) xs[x] = spread(t, bits, x + tx, true);
    for (int y = 0; y < down; ++y) { const uint32_t ys = spread(t, bits, y + ty, false); for (int x = 0; x < across; ++x) {
        const int64_t p = at + static_cast<int64_t>(y / sh * row + x / sw) * tile + (xs[x] | ys); if (p < 0 || p + size > n) return -2; const uint8_t* q = d + p; Dot b[16];
        if (bc1) colours(q, b, false); else if (bc3) { colours(q + 8, b, true); uint8_t a[16]; one_number(q, a); for (int i = 0; i < 16; ++i) b[i].a = a[i]; } else if (bc7) seven(q, b); else if (bc4 || bc5) { uint8_t u[16], v[16]; one_number(q, u); if (bc5) one_number(q + 8, v); for (int i = 0; i < 16; ++i) b[i] = {u[i], bc5 ? v[i] : u[i], bc5 ? static_cast<uint8_t>(255) : u[i], 255}; }
        else if (rgba) b[0] = {q[0], q[1], q[2], q[3]}; else if (bgra) b[0] = {q[2], q[1], q[0], q[3]}; else b[0] = {q[0], q[0], q[0], 255};
        for (int j = 0; j < step; ++j) for (int i = 0; i < step; ++i) if (const int X = x * step + i, Y = y * step + j; X < wide && Y < high) o[static_cast<size_t>(Y) * wide + X] = b[j * step + i];
    } }
    const size_t m = static_cast<size_t>(wide) * high; int most = 0; for (size_t i = 0; i < m; ++i) most = max<int>(most, o[i].a); const int done = most < 100 ? 2 : 1; if (done == 2) for (size_t i = 0; i < m; ++i) o[i].a = 255; // as a picture nothing to see through is meant here; the answer 2 tells of it
    double s[3]{}; size_t c = 0; for (size_t i = 0; i < m; ++i) if (o[i].a > 100) { s[0] += o[i].r; s[1] += o[i].g; s[2] += o[i].b; ++c; } if (!c) return done; for (double& v : s) v /= static_cast<double>(c);
    if (s[0] > 70 && s[1] < .22 * s[0] && s[2] < .3 * s[0]) for (size_t i = 0; i < m; ++i) { const int v = o[i].r; o[i] = {static_cast<uint8_t>(30 + v * 34 / 100), static_cast<uint8_t>(48 + v * 47 / 100), static_cast<uint8_t>(22 + v * 17 / 100), o[i].a}; } // leaves: only their pattern is stored, the game gives them their green
    else if (s[0] > 90 && s[2] > 90 && s[1] < .3 * min(s[0], s[2])) for (size_t i = 0; i < m; ++i) { const uint8_t v = static_cast<uint8_t>(150 + (o[i].r * 299 + o[i].g * 587 + o[i].b * 114) / 5000); o[i] = {v, v, v, o[i].a}; } // a stand-in for a picture that the game puts there
    return done;
}

// ---- drawing
struct Part { // one part of a model: a list of points, a list of triangles, and what it is painted with
    const uint8_t* data; int64_t size, points, index, uv; int32_t count, plain; /* 1: its points are three plain numbers, 2: so are its places on the picture, 4: its picture only holds the shape of letters or a shield, 8: it is the face of a sign */ float lo[3], step[3]; int32_t axis[3]; float scale; const uint8_t* paint; int32_t wide, high; float colour[3], place[12]; int64_t tint; const uint8_t* table; // of letters: where the number of the colour of each point is, and the eight colours
};
static_assert(sizeof(Part) == 184);
struct P3 { float x, y, z; };
static bool places(const Part& p, vector<P3>& o) // where its points stand
{
    if (p.count < 1 || p.points < 0 || p.points + static_cast<int64_t>(p.plain & 1 ? 12 : 8) * p.count > p.size) return false; o.resize(p.count);
    for (int i = 0; i < p.count; ++i) {
        float v[3]; if (p.plain & 1) memcpy(v, p.data + p.points + 12 * static_cast<int64_t>(i), 12); else { uint64_t q; memcpy(&q, p.data + p.points + 8 * static_cast<int64_t>(i), 8); const float a[3] = {static_cast<float>(q >> 8 & 0xFFFFFF), static_cast<float>((q & 0xFF) | (q >> 32 & 0xFFFF) << 8), static_cast<float>(q >> 48)}; for (int k = 0; k < 3; ++k) v[p.axis[k]] = p.lo[k] + a[k] * p.step[k]; }
        const float* m = p.place; o[i] = {m[0] * v[0] + m[1] * v[1] + m[2] * v[2] + m[3], m[4] * v[0] + m[5] * v[1] + m[6] * v[2] + m[7], m[8] * v[0] + m[9] * v[1] + m[10] * v[2] + m[11]};
    }
    return true;
}
template <class F> static bool triangles(const Part& p, F f)
{
    if (p.index < 0 || p.index + 12 > p.size) return false; uint32_t h[3]; memcpy(h, p.data + p.index, 12); const uint32_t n = h[0] & (h[0] & 0x40000000 ? 0xFFFF : 0x7FFFFFFF); if (!(h[0] >> 31) || n > 65535 || p.index + 12 + 16 * static_cast<int64_t>(n) + 4 * static_cast<int64_t>(h[1]) + 2 * static_cast<int64_t>(h[2]) > p.size) return false;
    const uint8_t *groups = p.data + p.index + 12, *t = groups + 16 * static_cast<size_t>(n), *refs = t + 4 * static_cast<size_t>(h[1]);
    for (uint32_t i = 0; i < h[1]; ++i) { uint32_t w, s; memcpy(&w, t + 4 * static_cast<size_t>(i), 4); if (w >> 21 >= n) continue; memcpy(&s, groups + 16 * static_cast<size_t>(w >> 21) + 4, 4); s &= 0xFFFF; uint16_t r[3]; bool ok = true; for (int k = 0; k < 3; ++k) { const uint32_t e = s + (w >> 7 * k & 127); if (e >= h[2]) { ok = false; break; } memcpy(&r[k], refs + 2 * static_cast<size_t>(e), 2); } if (ok && r[0] < p.count && r[1] < p.count && r[2] < p.count && r[0] != r[1] && r[1] != r[2] && r[0] != r[2]) f(r); }
    return true;
}
constexpr int kW = 400, kH = 300, kS = 2, kWS = kW * kS, kHS = kH * kS;
struct Image { vector<float> near_; vector<uint8_t> rgb; float fill = 0; bool light = false; }; // fill: how much of the room for it a thing takes; light: a bright background, for black things
static int draw(const Part* part, const vector<vector<P3>>& pts, int n, float turn, float tilt, bool own_light, Image& I, float* frame) // frame: the four edges of what is looked at; empty (first > second): everything
{
    const float a = turn * .0174532925f, b = tilt * .0174532925f, R[3][3] = {{cosf(a), sinf(a), 0}, {-sinf(a) * sinf(b), cosf(a) * sinf(b), cosf(b)}, {sinf(a) * cosf(b), -cosf(a) * cosf(b), sinf(b)}};
    float lo[2] = {9e9f, 9e9f}, hi[2] = {-9e9f, -9e9f}; for (const auto& L : pts) for (const P3& q : L) for (int i = 0; i < 2; ++i) { const float v = R[i][0] * q.x + R[i][1] * q.y + R[i][2] * q.z; lo[i] = min(lo[i], v); hi[i] = max(hi[i], v); }
    if (lo[0] > hi[0]) return 0; if (frame[0] <= frame[1]) { lo[0] = frame[0]; hi[0] = frame[1]; lo[1] = frame[2]; hi[1] = frame[3]; } const float k = min(.92f * kWS / max(hi[0] - lo[0], 1e-3f), .90f * kHS / max(hi[1] - lo[1], 1e-3f)), ox = kWS / 2.f - k * (lo[0] + hi[0]) / 2, oy = kHS / 2.f + k * (lo[1] + hi[1]) / 2;
    P3 li{.45f, -.55f, .70f}; if (own_light) li = {sinf(a) * .7f + .1f, -cosf(a) * .7f, .6f};
    I.near_.assign(static_cast<size_t>(kWS) * kHS, -9e9f); I.rgb.resize(static_cast<size_t>(3) * kWS * kHS); for (int y = 0; y < kHS; ++y) { const float g = 1.25f - .5f * y / kHS; uint8_t* o = I.rgb.data() + static_cast<size_t>(3) * kWS * y; for (int x = 0; x < kWS; ++x, o += 3) { o[0] = static_cast<uint8_t>((I.light ? 124 : 44) * g); o[1] = static_cast<uint8_t>((I.light ? 146 : 62) * g); o[2] = static_cast<uint8_t>((I.light ? 152 : 70) * g); } }
    int drawn = 0;
    for (int e = 0; e < n; ++e) {
        const Part& p = part[e]; const vector<P3>& L = pts[e]; if (L.empty()) continue; const bool shape = p.plain & 4 && p.table, many = shape && p.tint >= 0 && p.tint + 4 * static_cast<int64_t>(p.count) <= p.size, paint = p.paint && p.uv >= 0 && p.wide > 0 && p.high > 0 && p.uv + (p.plain & 2 ? 8 : 4) * static_cast<int64_t>(p.count) <= p.size;
        triangles(p, [&](const uint16_t* r) {
            const P3 &A = L[r[0]], &B = L[r[1]], &D = L[r[2]]; const P3 u{B.x - A.x, B.y - A.y, B.z - A.z}, v{D.x - A.x, D.y - A.y, D.z - A.z}, N{u.y * v.z - u.z * v.y, u.z * v.x - u.x * v.z, u.x * v.y - u.y * v.x}; const float l = sqrtf(N.x * N.x + N.y * N.y + N.z * N.z); if (l < 1e-12f) return;
            const float s = .62f + .38f * fabsf((N.x * li.x + N.y * li.y + N.z * li.z) / l); P3 q[3]; for (int i = 0; i < 3; ++i) { const P3& w = L[r[i]]; q[i] = {k * (R[0][0] * w.x + R[0][1] * w.y + R[0][2] * w.z) + ox, -k * (R[1][0] * w.x + R[1][1] * w.y + R[1][2] * w.z) + oy, R[2][0] * w.x + R[2][1] * w.y + R[2][2] * w.z}; }
            const float J = (q[1].x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (q[1].y - q[0].y); if (fabsf(J) < 1e-9f) return; const float j = 1 / J; float c[6]{}; if (paint && p.plain & 2) for (int i = 0; i < 3; ++i) { memcpy(c + 2 * i, p.data + p.uv + 8 * static_cast<int64_t>(r[i]), 8); if (!(fabsf(c[2 * i]) < 1e5f && fabsf(c[2 * i + 1]) < 1e5f)) return; } else if (paint) for (int i = 0; i < 3; ++i) { int16_t w[2]; memcpy(w, p.data + p.uv + 4 * static_cast<int64_t>(r[i]), 4); c[2 * i] = w[0] / 32767.f * p.scale; c[2 * i + 1] = w[1] / 32767.f * p.scale; }
            const int x0 = max(0, static_cast<int>(ceilf(min({q[0].x, q[1].x, q[2].x})))), x1 = min(kWS - 1, static_cast<int>(floorf(max({q[0].x, q[1].x, q[2].x})))), y0 = max(0, static_cast<int>(ceilf(min({q[0].y, q[1].y, q[2].y})))), y1 = min(kHS - 1, static_cast<int>(floorf(max({q[0].y, q[1].y, q[2].y})))); ++drawn;
            for (int y = y0; y <= y1; ++y) for (int x = x0; x <= x1; ++x) {
                const float f = ((x - q[0].x) * (q[2].y - q[0].y) - (q[2].x - q[0].x) * (y - q[0].y)) * j, g = ((q[1].x - q[0].x) * (y - q[0].y) - (x - q[0].x) * (q[1].y - q[0].y)) * j; if (f < -1e-4f || g < -1e-4f || f + g > 1.0001f) continue;
                const float z = q[0].z + f * (q[1].z - q[0].z) + g * (q[2].z - q[0].z); const size_t o = static_cast<size_t>(y) * kWS + x; if (z <= I.near_[o]) continue; float t[3] = {p.colour[0], p.colour[1], p.colour[2]};
                if (paint) { float U = c[0] + f * (c[2] - c[0]) + g * (c[4] - c[0]), V = c[1] + f * (c[3] - c[1]) + g * (c[5] - c[1]); U -= floorf(U); V -= floorf(V); const uint8_t* w;
                    if (shape) { // the numbers say how far it is to the edge of a letter: between the dots they are mixed, so the edges stay smooth
                        const float h = U * p.wide - .5f, v = V * p.high - .5f; const int a = static_cast<int>(floorf(h)), b = static_cast<int>(floorf(v)); const auto at = [&](int X, int Y) { return static_cast<float>(p.paint[4 * (static_cast<size_t>((Y + p.high) % p.high) * p.wide + (X + p.wide) % p.wide)]); };
                        const float m = h - a, l = v - b; if ((at(a, b) * (1 - m) + at(a + 1, b) * m) * (1 - l) + (at(a, b + 1) * (1 - m) + at(a + 1, b + 1) * m) * l < 122) continue; w = p.table + 3 * (many ? p.data[p.tint + 4 * static_cast<int64_t>(r[0]) + 2] & 7 : 0);
                    } else { w = p.paint + 4 * (static_cast<size_t>(min(p.high - 1, static_cast<int>(V * p.high))) * p.wide + min(p.wide - 1, static_cast<int>(U * p.wide))); if (w[3] < 96) continue; }
                    t[0] = w[0]; t[1] = w[1]; t[2] = w[2]; }
                I.near_[o] = z; for (int h = 0; h < 3; ++h) I.rgb[3 * o + h] = static_cast<uint8_t>(min(255.f, t[h] * s));
            }
        });
    }
    int x0 = kWS, x1 = -1, y0 = kHS, y1 = -1; for (int y = 0; y < kHS; ++y) for (int x = 0; x < kWS; ++x) if (I.near_[static_cast<size_t>(y) * kWS + x] > -8e9f) { x0 = min(x0, x); x1 = max(x1, x); y0 = min(y0, y); y1 = max(y1, y); }
    if (x1 < 0) return 0; frame[0] = (x0 - .5f - ox) / k; frame[1] = (x1 + .5f - ox) / k; frame[2] = (oy - y1 - .5f) / k; frame[3] = (oy - y0 + .5f) / k; I.fill = max((x1 - x0 + 1) / (.92f * kWS), (y1 - y0 + 1) / (.90f * kHS)); return drawn;
}
static int look(const Part* part, const vector<vector<P3>>& pts, int n, float turn, float tilt, bool own_light, Image& I) // some things have bits far away that nobody can see: then once more, closer
{
    float f[4] = {1, 0, 0, 0}; int o = draw(part, pts, n, turn, tilt, own_light, I, f); for (int i = 0; o && i < 3 && I.fill < .93f; ++i) o = draw(part, pts, n, turn, tilt, own_light, I, f); return o;
}
static vector<uint8_t> half(const vector<uint8_t>& a) // half the size, and sharp (Lanczos, three waves)
{
    static float w[12]; if (w[0] == 0) { float s = 0; for (int i = 0; i < 12; ++i) { const float d = (i - 5.5f) / 2 * 3.14159265f; w[i] = 3 * sinf(d) * sinf(d / 3) / (d * d); s += w[i]; } for (float& v : w) v /= s; }
    vector<float> m(static_cast<size_t>(3) * kW * kHS); for (int y = 0; y < kHS; ++y) for (int x = 0; x < kW; ++x) for (int c = 0; c < 3; ++c) { float s = 0; for (int i = 0; i < 12; ++i) s += w[i] * a[3 * (static_cast<size_t>(y) * kWS + clamp(2 * x - 5 + i, 0, kWS - 1)) + c]; m[3 * (static_cast<size_t>(y) * kW + x) + c] = s; }
    vector<uint8_t> o(static_cast<size_t>(3) * kW * kH); for (int y = 0; y < kH; ++y) for (int x = 0; x < 3 * kW; ++x) { float s = 0; for (int i = 0; i < 12; ++i) s += w[i] * m[static_cast<size_t>(clamp(2 * y - 5 + i, 0, kHS - 1)) * 3 * kW + x]; o[static_cast<size_t>(y) * 3 * kW + x] = static_cast<uint8_t>(clamp(s + .5f, 0.f, 255.f)); }
    return o;
}
static bool dark(const Image& I) // is nearly all of it black?
{
    size_t n = 0, d = 0; for (size_t i = 0; i < I.near_.size(); ++i) if (I.near_[i] > -8e9f) { ++n; d += I.rgb[3 * i] + I.rgb[3 * i + 1] + I.rgb[3 * i + 2] < 120; } return d * 10 > n * 7;
}
static float front(const Part* part, const vector<vector<P3>>& pts, int n, float turn) // above 0: from here one sees the face of a sign
{
    const float a = turn * .0174532925f; const P3 v{sinf(a), -cosf(a), 0}; float s = 0, all = 0, z[2]{}, m[2]{};
    for (int i = 0; i < n; ++i) { const bool face = part[i].plain & 8; for (const P3& q : pts[i]) { z[face] += q.x * v.x + q.y * v.y; ++m[face]; }
        if (face && !pts[i].empty()) triangles(part[i], [&](const uint16_t* r) { const P3 &A = pts[i][r[0]], &B = pts[i][r[1]], &D = pts[i][r[2]]; const P3 u{B.x - A.x, B.y - A.y, B.z - A.z}, w{D.x - A.x, D.y - A.y, D.z - A.z}, N{u.y * w.z - u.z * w.y, u.z * w.x - u.x * w.z, u.x * w.y - u.y * w.x}; s += N.x * v.x + N.y * v.y; all += sqrtf(N.x * N.x + N.y * N.y + N.z * N.z); }); }
    if (fabsf(s) > .1f * all || !m[0] || !m[1]) return s; return z[1] / m[1] - z[0] / m[0]; // a plate has two sides: then its frame and its post stand behind it
}
static float busy(const Image& I) // how much there is to see on the thing itself
{
    double s[3]{}, q[3]{}; size_t n = 0; for (size_t i = 0; i < I.near_.size(); ++i) if (I.near_[i] > -8e9f) { for (int c = 0; c < 3; ++c) { const double v = I.rgb[3 * i + c]; s[c] += v; q[c] += v * v; } ++n; } if (!n) return 0;
    float o = 0; for (int c = 0; c < 3; ++c) o += static_cast<float>(sqrt(max(0., q[c] / n - s[c] / n * (s[c] / n)))); return o;
}
static int jpeg(const vector<uint8_t>& rgb, uint8_t* out, int room)
{
    static thread_local IWICImagingFactory* wic = nullptr; if (!wic) { const HRESULT r = CoInitializeEx(nullptr, COINIT_MULTITHREADED); if (FAILED(r) && r != RPC_E_CHANGED_MODE) return -10; if (FAILED(CoCreateInstance(CLSID_WICImagingFactory, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&wic)))) { wic = nullptr; return -11; } }
    IStream* s = nullptr; IWICBitmapEncoder* e = nullptr; IWICBitmapFrameEncode* f = nullptr; IPropertyBag2* b = nullptr; int got = -12; vector<uint8_t> bgr(rgb.size()); for (size_t i = 0; i < rgb.size(); i += 3) { bgr[i] = rgb[i + 2]; bgr[i + 1] = rgb[i + 1]; bgr[i + 2] = rgb[i]; }
    if (SUCCEEDED(CreateStreamOnHGlobal(nullptr, TRUE, &s)) && SUCCEEDED(wic->CreateEncoder(GUID_ContainerFormatJpeg, nullptr, &e)) && SUCCEEDED(e->Initialize(s, WICBitmapEncoderNoCache)) && SUCCEEDED(e->CreateNewFrame(&f, &b))) {
        PROPBAG2 o{}; wchar_t name[] = L"ImageQuality"; o.pstrName = name; VARIANT v; VariantInit(&v); v.vt = VT_R4; v.fltVal = .84f; WICPixelFormatGUID p = GUID_WICPixelFormat24bppBGR;
        if (SUCCEEDED(b->Write(1, &o, &v)) && SUCCEEDED(f->Initialize(b)) && SUCCEEDED(f->SetSize(kW, kH)) && SUCCEEDED(f->SetPixelFormat(&p)) && IsEqualGUID(p, GUID_WICPixelFormat24bppBGR) && SUCCEEDED(f->WritePixels(kH, 3 * kW, static_cast<UINT>(bgr.size()), bgr.data())) && SUCCEEDED(f->Commit()) && SUCCEEDED(e->Commit())) {
            LARGE_INTEGER z{}; ULARGE_INTEGER at{}; ULONG n = 0; if (SUCCEEDED(s->Seek(z, STREAM_SEEK_END, &at)) && at.QuadPart <= static_cast<ULONGLONG>(room) && SUCCEEDED(s->Seek(z, STREAM_SEEK_SET, nullptr)) && SUCCEEDED(s->Read(out, static_cast<ULONG>(at.QuadPart), &n)) && n == at.QuadPart) got = static_cast<int>(n);
        }
    }
    if (b) b->Release(); if (f) f->Release(); if (e) e->Release(); if (s) s->Release(); return got;
}
// the picture of a thing, 400 x 300. out: the JPEG; gives back its length, 0 when there is nothing to see, below 0 when something went wrong
extern "C" __declspec(dllexport) int photo_draw(const Part* part, int n, int house, uint8_t* out, int room)
{
    vector<vector<P3>> pts(max(0, n)); P3 lo{9e9f, 9e9f, 9e9f}, hi{-9e9f, -9e9f, -9e9f}; vector<P3> all; vector<char> used;
    for (int i = 0; i < n; ++i) { // only points that triangles use count for the size
        if (!places(part[i], all)) continue; used.assign(all.size(), 0); if (!triangles(part[i], [&](const uint16_t* r) { used[r[0]] = used[r[1]] = used[r[2]] = 1; })) continue; int first = -1; for (size_t k = 0; k < all.size(); ++k) if (used[k]) { if (first < 0) first = static_cast<int>(k); const P3& q = all[k]; if (!(fabsf(q.x) < 1e5f && fabsf(q.y) < 1e5f && fabsf(q.z) < 1e5f)) { first = -1; break; } } if (first < 0) continue;
        for (size_t k = 0; k < all.size(); ++k) { if (!used[k]) { all[k] = all[first]; continue; } const P3& q = all[k]; lo = {min(lo.x, q.x), min(lo.y, q.y), min(lo.z, q.z)}; hi = {max(hi.x, q.x), max(hi.y, q.y), max(hi.z, q.z)}; } pts[i] = all;
    }
    if (lo.x > hi.x) return 0; const float s[3] = {hi.x - lo.x, hi.y - lo.y, hi.z - lo.z}, big = max({s[0], s[1], s[2]}); const int thin = s[0] <= s[1] && s[0] <= s[2] ? 0 : s[1] <= s[2] ? 1 : 2; float turn = 35, tilt = house || s[2] > .08f * big ? 20.f : 48.f;
    if (!house) { if (thin == 0 && s[0] < .25f * s[1]) turn = -62; else if (thin == 1 && s[1] < .25f * s[0]) turn = 26; } // a flat thing is seen from its broad side
    const float mid = s[0] + s[1] + s[2] - big - s[thin]; const bool flat = !house && thin != 2 && s[thin] < .35f * mid; bool face = false; for (int i = 0; i < n; ++i) face |= (part[i].plain & 8) != 0;
    static thread_local Image I; I.light = false; const bool own = turn != 35; if (face && front(part, pts, n, turn) < 0) turn += 180; if (!look(part, pts, n, turn, tilt, own || turn > 180, I)) return 0; vector<uint8_t> a = half(I.rgb);
    if (const float one = busy(I); flat && !face) { if (look(part, pts, n, turn + 180, tilt, true, I) && busy(I) > one * 1.25f) { a = half(I.rgb); turn += 180; } else look(part, pts, n, turn, tilt, own, I); } // a flat thing is looked at from both sides; its back counts when there is clearly more to see
    if (dark(I)) { I.light = true; if (look(part, pts, n, turn, tilt, own || turn > 180, I)) a = half(I.rgb); }
    return jpeg(a, out, room);
}
