// plants.cpp: plants of one kind in the form in which the game keeps them (plants.py makes the files round them).
#define NOMINMAX
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <climits>
#include <cstring>
#include <numeric>
#include <unordered_map>
#include <vector>

namespace {
struct Plant { float x, y, z, turn, size; uint32_t tint; }; // where it stands, how it is turned (radians), its size (1 = as the game made it), its shade (0xFFBBGGRR: red is the lowest byte)
struct Raw { float x, y, z; uint16_t kind; uint8_t turn, size; uint32_t tint; }; static_assert(sizeof(Raw) == 20 && sizeof(Plant) == 24); // the same in plants.bin
constexpr uint32_t kWhite = 0xFFFFFFFF, kGreen = 0xFF165B44; // the leaves of most trees are white pictures, and the game gives them this green: 68, 91, 22

// a small ball round all of them
void ball(const Plant* p, int n, float* c, float& r)
{
    const auto far_from = [&](const float* a) { int best = 0; float d = -1; for (int i = 0; i < n; ++i) if (const float e = std::hypot(p[i].x - a[0], p[i].y - a[1], p[i].z - a[2]); e > d) d = e, best = i; return std::pair{best, d}; };
    const float first[3] = {p[0].x, p[0].y, p[0].z}; const Plant& a = p[far_from(first).first]; const float from[3] = {a.x, a.y, a.z}; const Plant& b = p[far_from(from).first];
    c[0] = (a.x + b.x) / 2, c[1] = (a.y + b.y) / 2, c[2] = (a.z + b.z) / 2; r = std::hypot(a.x - b.x, a.y - b.y, a.z - b.z) / 2;
    for (int t = 0; t < 14; ++t) { const auto [i, d] = far_from(c); if (d <= r + 1e-4f) break; r = (r + d) / 2; const float k = (d - r) / d; c[0] += (p[i].x - c[0]) * k, c[1] += (p[i].y - c[1]) * k, c[2] += (p[i].z - c[2]) * k; }
    r = far_from(c).second;
}
}

// One row of a list. hi, lo: the box of the 3D model; seen: from how far. In the near list the biggest plant is seen from as many times farther as it is bigger than usual, because only there the game puts its twin; near: 1 for the near list; partner: which row of the far list belongs to this one (-1: none; in the far list itself: 0, or -1 if it stands alone).
// record: 368 bytes, one of the game's as a pattern; places: 64 bytes a plant; box: gets the lowest and the highest corner of all of them
extern "C" __declspec(dllexport) void plant_row(const Plant* p, int n, const float* hi, const float* lo, float seen, int near, int partner, uint64_t name, uint32_t model, uint8_t* record, uint8_t* places, float* box)
{
    float wide = 0, least = 1e9f, most = 0, L[3] = {1e9f, 1e9f, 1e9f}, H[3] = {-1e9f, -1e9f, -1e9f};
    for (const float a : {hi[0], lo[0]}) for (const float b : {hi[1], lo[1]}) wide = std::max(wide, std::hypot(a, b));
    for (int i = 0; i < n; ++i) {
        const Plant& q = p[i]; const float r = wide * q.size, c = std::cos(q.turn) * q.size, s = std::sin(q.turn) * q.size;
        least = std::min(least, q.size), most = std::max(most, q.size); L[0] = std::min(L[0], q.x - r), L[1] = std::min(L[1], q.y - r), L[2] = std::min(L[2], q.z + lo[2] * q.size); H[0] = std::max(H[0], q.x + r), H[1] = std::max(H[1], q.y + r), H[2] = std::max(H[2], q.z + hi[2] * q.size);
        const float m[16] = {c, -s, 0, q.x, s, c, 0, q.y, 0, 0, q.size, q.z, 1 / q.size, 0, 1 / q.size, 0}; std::memcpy(places + 64 * static_cast<size_t>(i), m, 64); std::memcpy(places + 64 * static_cast<size_t>(i) + 52, &q.tint, 4);
    }
    if (near) seen *= std::max(1.f, most);
    const auto put = [&](int at, auto v) { std::memcpy(record + at, &v, sizeof v); };
    const auto pair = [&](int at, int a, int b) { put(at, static_cast<uint16_t>(a)); put(at + 2, static_cast<uint16_t>(b)); };
    float c[3], r; ball(p, n, c, r); put(0x20, name); put(0x38, c[0]); put(0x3C, c[1]); put(0x40, c[2]); put(0x44, model); put(0x60, r + seen); put(0x68, near || partner < 0 ? 0u : 1u); pair(0x98, n, n);
    if (near && partner >= 0) put(0x5C, 0xFFFF0000u | static_cast<uint32_t>(partner)), pair(0x88, n, n);
    else if (near) put(0x5C, 0xFFFFFFFFu), record[0x7E] = 5, record[0x7F] = 0xFF, put(0x80, 0u), put(0x84, 0u), pair(0x88, 0, 0);
    for (int k = 0; k < 4; ++k) put(0xA0 + 4 * k, L[k % 3]), put(0xB0 + 4 * k, H[k % 3]);
    const float w = std::max(H[0] - L[0], H[1] - L[1]) / 32; uint32_t grid[32]{}; const auto cell = [&](float v) { return std::clamp(static_cast<int>(v / w), 0, 31); }; // which squares of their box have something in them
    for (int i = 0; i < n; ++i) { const float e = wide * p[i].size, x = p[i].x - L[0], y = p[i].y - L[1]; for (int j = cell(y - e); j <= cell(y + e); ++j) for (int k = cell(x - e); k <= cell(x + e); ++k) grid[j] |= 1u << k; }
    std::memcpy(record + 0xC0, grid, 128); put(0x140, w); const auto cells = [&](int k) { return static_cast<uint8_t>(std::clamp(static_cast<int>(std::ceil((H[k] - L[k]) / w - 1e-3f)), 1, 32)); };
    record[0x144] = cells(0), record[0x145] = cells(1), record[0x146] = 32, record[0x147] = 0; pair(0x150, (n + 31) / 32, n); put(0x160, least); put(0x164, most); put(0x168, seen); put(0x16C, near ? 1u : 0u);
    for (int k = 0; k < 3; ++k) box[k] = L[k], box[3 + k] = H[k];
}

// The little pictures that stand for plants far away: 16 bytes each. picture: which picture of the game's own book of plants belongs to each of them.
// head: lowest corner, highest corner, least and greatest size, the middle, and how far the farthest is from it
extern "C" __declspec(dllexport) void plant_pictures(const Plant* p, int n, const uint16_t* picture, uint8_t* out, float* head)
{
    float L[3] = {1e9f, 1e9f, 1e9f}, H[3] = {-1e9f, -1e9f, -1e9f}, least = 1e9f, most = 0, far_ = 0; double middle[3]{};
    for (int i = 0; i < n; ++i) { const float v[3] = {p[i].x, p[i].y, p[i].z}; for (int k = 0; k < 3; ++k) L[k] = std::min(L[k], v[k]), H[k] = std::max(H[k], v[k]), middle[k] += v[k]; least = std::min(least, p[i].size), most = std::max(most, p[i].size); }
    for (int k = 0; k < 3; ++k) H[k] = std::max(H[k], L[k] + .5f), middle[k] /= n;
    const float span = std::max(1e-4f, most - least); most = least + span;
    const auto spread = [](uint32_t v) { v &= 0xFFFF; v = (v | v << 8) & 0x00FF00FF; v = (v | v << 4) & 0x0F0F0F0F; v = (v | v << 2) & 0x33333333; return (v | v << 1) & 0x55555555; };
    std::vector<std::pair<uint32_t, int>> order(n); // neighbours side by side
    for (int i = 0; i < n; ++i) order[i] = {spread(static_cast<uint32_t>(p[i].x - L[0])) | spread(static_cast<uint32_t>(p[i].y - L[1])) << 1, i};
    std::sort(order.begin(), order.end());
    for (const auto& [_, i] : order) {
        const Plant& q = p[i]; const float v[3] = {q.x, q.y, q.z}; uint16_t at[3];
        for (int k = 0; k < 3; ++k) at[k] = static_cast<uint16_t>(std::clamp(std::round((v[k] - L[k]) / ((H[k] - L[k]) / 65535)), 0.f, 65535.f));
        far_ = std::max(far_, static_cast<float>(std::sqrt((v[0] - middle[0]) * (v[0] - middle[0]) + (v[1] - middle[1]) * (v[1] - middle[1]) + (v[2] - middle[2]) * (v[2] - middle[2]))));
        const uint8_t size = static_cast<uint8_t>(std::clamp(std::round((q.size - least) / span * 255), 0.f, 255.f)); float d = q.turn * 57.2957795f; d -= 360 * std::floor(d / 360);
        std::memcpy(out, at, 6); out[6] = out[7] = 128; std::memcpy(out + 8, &q.tint, 3); out[11] = out[12] = size; out[13] = static_cast<uint8_t>(static_cast<int>(d / 5) % 72); std::memcpy(out + 14, picture + i, 2); out += 16; // 128, 128: upright
    }
    const float h[12] = {L[0], L[1], L[2], H[0], H[1], H[2], least, most, static_cast<float>(middle[0]), static_cast<float>(middle[1]), static_cast<float>(middle[2]), far_}; std::memcpy(head, h, sizeof h);
}

// All plants of a map at once, from the 20 bytes each has in plants.bin to the form above: square by square (side: metres) and kind by kind, in the order in which they first appear.
// kind: for each kind of the plan the first one with the same number, or -1 for one that nobody knows; green: 1 = white leaves mean the game's own green.
// runs: 4 numbers for every kind in a square: column, row, kind, how many. Gives back how many of these there are; -1: a plant stands outside of the map
extern "C" __declspec(dllexport) int plants_sort(const uint8_t* raw, int n, const int* kind, const uint8_t* green, int kinds, double x0, double y0, int w, int h, int side, Plant* out, int* runs)
{
    struct Run { int square, kind, first, n, at; }; std::vector<Run> R; std::unordered_map<uint64_t, int> known; const int wide = (w + side - 1) / side, high = (h + side - 1) / side;
    std::vector<int> begins(static_cast<size_t>(wide) * high, INT_MAX), of(n, -1); uint64_t last = ~0ull; int last_run = -1;
    for (int i = 0; i < n; ++i) {
        Raw q; std::memcpy(&q, raw + 20 * static_cast<size_t>(i), 20); const double x = q.x - x0, y = q.y - y0; if (!(x >= 0 && x < w && y >= 0 && y < h) || q.kind >= kinds) return -1;
        const int k = kind[q.kind], s = static_cast<int>(x) / side + static_cast<int>(y) / side * wide; if (k < 0) continue;
        if (const uint64_t key = static_cast<uint64_t>(s) << 32 | static_cast<uint32_t>(k); key != last) { const auto [f, fresh] = known.try_emplace(key, static_cast<int>(R.size())); if (fresh) R.push_back({s, k, i, 0, 0}), begins[s] = std::min(begins[s], i); last = key, last_run = f->second; }
        ++R[last_run].n, of[i] = last_run;
    }
    std::vector<int> order(R.size()); std::iota(order.begin(), order.end(), 0);
    std::sort(order.begin(), order.end(), [&](int a, int b) { const Run &p = R[a], &q = R[b]; return begins[p.square] != begins[q.square] ? begins[p.square] < begins[q.square] : p.first < q.first; });
    int at = 0; for (const int i : order) { Run& r = R[i]; r.at = at, at += r.n; const int v[4] = {r.square % wide, r.square / wide, r.kind, r.n}; std::memcpy(runs, v, sizeof v), runs += 4; }
    for (int i = 0; i < n; ++i) if (of[i] >= 0) {
        Raw q; std::memcpy(&q, raw + 20 * static_cast<size_t>(i), 20); // the game keeps a plant's axes in rows, so it is turned the other way round than an object (measured with its own hedges)
        out[R[of[i]].at++] = {q.x, q.y, q.z, static_cast<float>(-static_cast<int>(q.turn) * 6.283185307179586 / 256), static_cast<float>(std::max<int>(5, q.size) / 100.0), q.tint == kWhite && green[q.kind] ? kGreen : q.tint};
    }
    return static_cast<int>(R.size());
}

// One kind in one square, quarter by quarter; x, y: the middle of the square. counts: how many stand in each
extern "C" __declspec(dllexport) void plants_quarters(const Plant* p, int n, float x, float y, Plant* out, int* counts)
{
    for (int k = 0; k < 4; ++k) { int c = 0; for (int i = 0; i < n; ++i) if ((p[i].x >= x) + 2 * (p[i].y >= y) == k) *out++ = p[i], ++c; counts[k] = c; }
}

// The horizon: which tree goes into which list of pictures. runs, all: what plants_sort made; high: for every run the height of its kind in metres, 0: it gets no picture. Each square (side: metres) has a list of its own;
// one with too many trees (full: how many a list takes) is shared out evenly among several. In a map full of forests the squares would leave too many lists half empty: then all trees are shared out together. More than all lists take: the highest ones.
// out, kind: the trees list by list, and which kind each is; lists: 2 numbers for each: which list, how many trees. Gives back how many lists there are
extern "C" __declspec(dllexport) int plants_far(const Plant* all, const int* runs, int n, const float* high, double x0, double y0, int side, int wide, int squares, int free_, int full, Plant* out, uint16_t* kind, int* lists)
{
    std::vector<int> pick, run; std::vector<float> tall; int at = 0;
    for (int r = 0; r < n; ++r) { const int c = runs[4 * r + 3]; if (high[r] > 0) for (int i = 0; i < c; ++i) pick.push_back(at + i), run.push_back(r), tall.push_back(high[r] * all[at + i].size); at += c; }
    std::vector<int> q(pick.size()); std::iota(q.begin(), q.end(), 0); // places in pick
    if (const size_t room = static_cast<size_t>(free_) * full; q.size() > room) { std::nth_element(q.begin(), q.begin() + room, q.end(), [&](int a, int b) { return tall[a] != tall[b] ? tall[a] > tall[b] : a < b; }); q.resize(room); std::sort(q.begin(), q.end()); }
    std::vector<std::vector<int>> G(squares); int need = 0, done = 0; for (const int i : q) { const Plant& p = all[pick[i]]; G[static_cast<int>(p.x - x0) / side + static_cast<int>(p.y - y0) / side * wide].push_back(i); }
    std::vector<int> more; for (int s = squares; s < free_; ++s) more.push_back(s); for (int s = 0; s < squares; ++s) if (G[s].empty()) more.push_back(s); else need += (static_cast<int>(G[s].size()) + full - 1) / full; // last the lists of squares without a tree
    size_t next = 0; const auto cut = [&](const auto& self, int* a, int c, int list, int parts) -> void {
        if (parts < 2) { for (int i = 0; i < c; ++i) *out++ = all[pick[a[i]]], *kind++ = static_cast<uint16_t>(runs[4 * run[a[i]] + 2]); lists[2 * done] = list, lists[2 * done + 1] = c, ++done; return; }
        float L[2] = {1e9f, 1e9f}, H[2] = {-1e9f, -1e9f}; const auto v = [&](int i, int e) { const Plant& p = all[pick[i]]; return e ? p.y : p.x; };
        for (int i = 0; i < c; ++i) for (int e = 0; e < 2; ++e) L[e] = std::min(L[e], v(a[i], e)), H[e] = std::max(H[e], v(a[i], e)); const int e = H[1] - L[1] > H[0] - L[0];
        std::stable_sort(a, a + c, [&](int i, int j) { return v(i, e) < v(j, e); }); const int half = static_cast<int>(static_cast<int64_t>(c) * (parts / 2) / parts);
        self(self, a, half, list, parts / 2); const int other = more[next++]; self(self, a + half, c - half, other, parts - parts / 2);
    };
    if (need > free_) { more.resize(free_ - 1); std::iota(more.begin(), more.end(), 1); const int c = static_cast<int>(q.size()); q.clear(); for (const auto& g : G) q.insert(q.end(), g.begin(), g.end()); cut(cut, q.data(), c, 0, (c + full - 1) / full); }
    else for (int s = 0; s < squares; ++s) if (!G[s].empty()) cut(cut, G[s].data(), static_cast<int>(G[s].size()), s, (static_cast<int>(G[s].size()) + full - 1) / full);
    return done;
}
