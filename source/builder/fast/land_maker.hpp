// land_maker.hpp: land for a new map, made out of a number. The same number, style, size and wishes give the same land on every PC: nothing here asks the PC's own mathematics or its number of cores for an opinion.
//   land_maker::Wish w; w.seed = 7; w.style = land_maker::Volcano; w.size = land_maker::Medium;
//   const land_maker::Land l = land_maker::make(w);   // heights and paint every 2 m, rock, lakes, and where one arrives
//   land_maker::preview(w, 512, 512, dots);           // the same land seen from above, for rolling again and again
// How an island comes to be:
//   1. A few thick, round lines draw its outline, like clay sausages laid on a table, and noise pushes them about. Where the coast is sandy, the bays between two headlands get round beaches; elsewhere it stays ragged.
//   2. Other lines say where hills and mountains rise. Where there are none, the land stays flat: that is where towns go.
//   3. It rains. The land comes up while every stream digs as deep as the water above it lets it (the stream power law, solved from the sea upwards: Braun and Willett 2013), first roughly, then finer and finer. So all valleys run down to the sea.
//   4. Beaches, cliffs, plains, valleys with a flat floor, craters, table mountains, dunes and the sea bed get their shape. Nothing is steeper than kSteepest.
//   5. Sand, grass, leaves and rock are painted, as somebody would do it by hand in the editor.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <bit>
#include <cmath>
#include <cstdint>
#include <thread>
#include <vector>
#if defined(__FAST_MATH__)
#error land_maker.hpp: with -ffast-math (or /fp:fast in clang) the same number would make another land. Microsoft's /fp:fast is fine, the next lines switch it off
#endif
#if defined(_MSC_VER)
#pragma float_control(precise, on, push) // whoever includes this may be built with /fp:fast: here every sum has to come out alike everywhere
#endif
#if defined(__clang__)
#pragma STDC FP_CONTRACT OFF
#elif defined(_MSC_VER)
#pragma fp_contract(off) // a sum and a product in one step would be rounded differently
#endif

namespace land_maker
{
enum Style { Tropical, Mountain, Volcano, Chain, Bay, Green, Desert, Fjords, Styles };
enum Size { Small, Medium, Large, Huge, Giant, Sizes };
constexpr const char* kStyle[Styles] = {"Tropical island", "Mountain island", "Volcano island", "Island chain", "Horseshoe bay", "Green plains", "Desert island", "Fjords"};
constexpr const char* kSize[Sizes] = {"Small", "Medium", "Large", "Huge", "Giant"};
constexpr float kReach[Sizes] = {500, 1000, 2000, 4000, 8000};  // metres from the middle of the land to its farthest coast
constexpr int kHalf[Sizes] = {896, 1408, 2368, 4352, 8704};     // metres from the middle to the edge of all that is changed, the slope down to the sea bed included: whole fields of 64 m
constexpr float kHighest[Sizes] = {500, 500, 500, 1000, 1500};  // metres: no top is higher
constexpr float kFloor = -60, kSteepest = 2.2f;                 // the sea bed; metres up for a metre across, 65 degrees
struct Wish { uint32_t seed = 1; int style = Tropical, size = Medium; float high = .5f, ragged = .5f, wood = .5f; }; // the three wishes go from 0 to 1: how mountainous, how ragged the coast, how much forest

// ---- numbers that are the same everywhere ----
constexpr float kTurn = 6.28318531f;
inline int down(float x) { const int i = static_cast<int>(x); return i - (x < static_cast<float>(i) ? 1 : 0); }
inline float part(float x) { return x < 0 ? 0.f : x > 1 ? 1.f : x; }
inline float ease(float t) { t = part(t); return t * t * (3 - 2 * t); }
inline float mix(float a, float b, float t) { return a + (b - a) * t; }
inline float join(float a, float b, float k) { const float h = std::max(k - std::fabs(a - b), 0.f) / k; return std::max(a, b) + h * h * k * .25f; } // the larger one, and round where they meet
inline float meet(float a, float b, float k) { return -join(-a, -b, k); }                                                                         // the smaller one
inline float away(float x, float y) { return std::sqrt(x * x + y * y); }
inline float swing(float t) // a sine, t in whole turns
{
    t += .5f; t = t - static_cast<float>(down(t)) - .5f; const float a = std::fabs(t) <= .25f ? t : t > 0 ? .5f - t : -.5f - t, x = a * kTurn, q = x * x; return x * (1 + q * (-.16666667f + q * (.00833333f + q * (-.00019841f + q * 2.7526e-6f))));
}
inline float swing4(float t) { return swing(t + .25f); } // a cosine
inline float two(float x) // 2 to the power of x
{
    x = std::clamp(x, -120.f, 120.f); const int i = down(x); const float f = x - static_cast<float>(i); return std::bit_cast<float>(static_cast<uint32_t>(i + 127) << 23) * (1 + f * (.69314718f + f * (.24022651f + f * (.05550411f + f * (.00961813f + f * (.00133336f + f * .000154f))))));
}
inline float power(float x, float p) // x to the power of p
{
    if (x <= 1e-20f) return 0; const uint32_t b = std::bit_cast<uint32_t>(x); int e = static_cast<int>(b >> 23) - 127; float m = std::bit_cast<float>((b & 0x7FFFFFu) | 0x3F800000u); if (m > 1.41421356f) m *= .5f, ++e; const float t = (m - 1) / (m + 1), q = t * t; return two(p * (static_cast<float>(e) + t * (2.88539129f + q * (.96179669f + q * (.57708f + q * (.4122f + q * .33f))))));
}
inline float fade(float x) { return two(-1.44269504f * x); } // 1 at 0, and less and less
inline float bearing(float y, float x) // which way a place lies, in turns, from -.5 to .5
{
    const float a = std::fabs(x), b = std::fabs(y), m = std::max(a, b); if (m <= 0) return 0; const float t = std::min(a, b) / m, s = t * t; float r = ((-.0464964749f * s + .15931422f) * s - .327622764f) * s * t + t; if (b > a) r = kTurn / 4 - r; if (x < 0) r = kTurn / 2 - r; return (y < 0 ? -r : r) / kTurn;
}
// ---- chance ----
inline uint32_t lot(int i, int j, uint32_t s) { uint32_t h = static_cast<uint32_t>(i) * 374761393u + static_cast<uint32_t>(j) * 668265263u + s * 2246822519u + 77u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return h ^ h >> 15; }
inline float chance(int i, int j, uint32_t s) { return static_cast<float>(lot(i, j, s) >> 8) / 16777216.f; } // 0 to 1
struct Dice { uint32_t s; int n = 0; float next() { return chance(n++, 7, s); } float in(float a, float b) { return a + (b - a) * next(); } int pick(int a, int b) { return a + std::min(b - a, static_cast<int>(next() * static_cast<float>(b - a + 1))); } bool luck(float p) { return next() < p; } float side() { return next() < .5f ? -1.f : 1.f; } template <int N> std::array<float, N> some() { std::array<float, N> o; for (float& u : o) u = next(); return o; } };
// C++ does not say in which order the parts of a call are worked out: f(d.next(), d.next()) could give another land with another compiler. So never more than one throw in one call or sum: some<3>() throws first, mix(a, b, u[0]) uses it
inline float hills(float x, float y, uint32_t s) // soft hills and hollows, one about every metre, -1 to 1
{
    static constexpr float way[32][2] = {{0.9987955f, 0.0490677f}, {0.9700313f, 0.2429802f}, {0.9039893f, 0.4275551f}, {0.8032075f, 0.5956993f}, {0.6715590f, 0.7409511f}, {0.5141027f, 0.8577286f}, {0.3368899f, 0.9415441f}, {0.1467305f, 0.9891765f}, {-0.0490677f, 0.9987955f}, {-0.2429802f, 0.9700313f}, {-0.4275551f, 0.9039893f}, {-0.5956993f, 0.8032075f}, {-0.7409511f, 0.6715590f}, {-0.8577286f, 0.5141027f}, {-0.9415441f, 0.3368899f}, {-0.9891765f, 0.1467305f}, {-0.9987955f, -0.0490677f}, {-0.9700313f, -0.2429802f}, {-0.9039893f, -0.4275551f}, {-0.8032075f, -0.5956993f}, {-0.6715590f, -0.7409511f}, {-0.5141027f, -0.8577286f}, {-0.3368899f, -0.9415441f}, {-0.1467305f, -0.9891765f}, {0.0490677f, -0.9987955f}, {0.2429802f, -0.9700313f}, {0.4275551f, -0.9039893f}, {0.5956993f, -0.8032075f}, {0.7409511f, -0.6715590f}, {0.8577286f, -0.5141027f}, {0.9415441f, -0.3368899f}, {0.9891765f, -0.1467305f}};
    const int i = down(x), j = down(y); const float u = x - static_cast<float>(i), v = y - static_cast<float>(j), p = u * u * u * (u * (u * 6 - 15) + 10), q = v * v * v * (v * (v * 6 - 15) + 10); const auto at = [&](int a, int b) { const float* const g = way[lot(i + a, j + b, s) >> 27]; return g[0] * (u - static_cast<float>(a)) + g[1] * (v - static_cast<float>(b)); };
    const float a = at(0, 0), b = at(1, 0), c = at(0, 1), d = at(1, 1); return 1.42f * ((a + (b - a) * p) * (1 - q) + (c + (d - c) * p) * q);
}
inline float rough(float x, float y, uint32_t s, int many, float less = .5f) { float o = 0, a = 1, all = 0; for (int k = 0; k < many; ++k) { o += a * hills(x, y, s + static_cast<uint32_t>(k) * 101u); all += a; a *= less; x = x * 2.03f + 17.3f; y = y * 2.03f - 9.1f; } return o / all; }

// ---- a square of numbers over all of the land ----
struct Sheet
{
    int n = 0; float half = 1, d = 1; std::vector<float> v; // n x n places, d metres apart; the first one lies half a step inside of the south-west corner
    void make(int n_, float half_, float with = 0) { n = n_; half = half_; d = 2 * half / static_cast<float>(n); v.assign(static_cast<size_t>(n) * static_cast<size_t>(n), with); }
    float x(int i) const { return (static_cast<float>(i) + .5f) * d - half; }
    size_t at(int i, int j) const { return static_cast<size_t>(std::clamp(j, 0, n - 1)) * static_cast<size_t>(n) + static_cast<size_t>(std::clamp(i, 0, n - 1)); }
    float flat(float X, float Y) const // between four places
    {
        const float a = std::clamp((X + half) / d - .5f, 0.f, static_cast<float>(n) - 1.001f), b = std::clamp((Y + half) / d - .5f, 0.f, static_cast<float>(n) - 1.001f); const int i = static_cast<int>(a), j = static_cast<int>(b); const float u = a - static_cast<float>(i), w = b - static_cast<float>(j); const float* const p = &v[static_cast<size_t>(j) * static_cast<size_t>(n) + static_cast<size_t>(i)];
        return (p[0] * (1 - u) + p[1] * u) * (1 - w) + (p[n] * (1 - u) + p[n + 1] * u) * w;
    }
    float round(float X, float Y) const // between sixteen: no corners
    {
        const float a = (X + half) / d - .5f, b = (Y + half) / d - .5f; const int i = down(a), j = down(b); if (i < 1 || j < 1 || i + 2 >= n || j + 2 >= n) return flat(X, Y); const float u = a - static_cast<float>(i), w = b - static_cast<float>(j); const float* const p = &v[static_cast<size_t>(j - 1) * static_cast<size_t>(n) + static_cast<size_t>(i - 1)];
        const float u0 = u * (u * (2 - u) - 1) * .5f, u1 = (u * u * (3 * u - 5) + 2) * .5f, u2 = u * (u * (4 - 3 * u) + 1) * .5f, u3 = u * u * (u - 1) * .5f; const auto row = [&](int k) { const float* const q = p + static_cast<ptrdiff_t>(k) * n; return q[0] * u0 + q[1] * u1 + q[2] * u2 + q[3] * u3; };
        return row(0) * (w * (w * (2 - w) - 1) * .5f) + row(1) * ((w * w * (3 * w - 5) + 2) * .5f) + row(2) * (w * (w * (4 - 3 * w) + 1) * .5f) + row(3) * (w * w * (w - 1) * .5f);
    }
};
template <class F> void rows(int n, int threads, const F& f) // f(from, to) for all n rows; who does which row changes nothing in what comes out
{
    if (threads <= 1 || n < 64) { f(0, n); return; } std::atomic<int> next{0}; const int step = std::max(8, n / (threads * 6)); const auto work = [&] { for (int a; (a = next.fetch_add(step)) < n;) f(a, std::min(n, a + step)); };
    std::vector<std::thread> t; try { for (int i = 1; i < threads; ++i) t.emplace_back(work); } catch (...) {} work(); for (std::thread& q : t) q.join();
}
inline void measure(Sheet& f, int times = 2) // the numbers become metres from the line where they were 0: more than 0 on the side where they were
{
    const int n = f.n; const float d = f.d; const size_t w = static_cast<size_t>(n); std::vector<float> o(f.v.size(), 1e9f); std::vector<uint8_t> known(f.v.size(), 0); constexpr float no = 1e9f;
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) {
        const size_t i = static_cast<size_t>(y) * w + static_cast<size_t>(x); const float a = f.v[i]; float tx = no, ty = no; const auto look = [&](size_t k, float& t) { const float b = f.v[k]; if ((a > 0) != (b > 0)) t = std::min(t, d * std::fabs(a) / std::max(1e-9f, std::fabs(a) + std::fabs(b))); };
        if (x > 0) look(i - 1, tx); if (x + 1 < n) look(i + 1, tx); if (y > 0) look(i - w, ty); if (y + 1 < n) look(i + w, ty); if (tx >= no && ty >= no) continue; o[i] = tx >= no ? ty : ty >= no ? tx : tx * ty / std::max(1e-6f, away(tx, ty)); known[i] = 1;
    }
    const auto step = [&](int x, int y) { const size_t i = static_cast<size_t>(y) * w + static_cast<size_t>(x); if (known[i]) return; float a = std::min(x > 0 ? o[i - 1] : no, x + 1 < n ? o[i + 1] : no), b = std::min(y > 0 ? o[i - w] : no, y + 1 < n ? o[i + w] : no); if (a > b) std::swap(a, b); if (a >= no) return; const float q = b - a >= d ? a + d : .5f * (a + b + std::sqrt(2 * d * d - (b - a) * (b - a))); if (q < o[i]) o[i] = q; };
    for (int t = 0; t < times; ++t) { for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) step(x, y); for (int y = 0; y < n; ++y) for (int x = n; x-- > 0;) step(x, y); for (int y = n; y-- > 0;) for (int x = n; x-- > 0;) step(x, y); for (int y = n; y-- > 0;) for (int x = 0; x < n; ++x) step(x, y); }
    for (size_t i = 0; i < o.size(); ++i) f.v[i] = f.v[i] > 0 ? o[i] : -o[i];
}

inline Sheet filled(const Sheet& f, float ring) // every bay a ring of this size does not fit into fills up. Round the square there is sea without an end
{
    const int more = static_cast<int>(ring / f.d) + 3, n = f.n; Sheet a; a.make(n + 2 * more, f.half + static_cast<float>(more) * f.d, -1); for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) a.v[a.at(i + more, j + more)] = f.v[f.at(i, j)] > 0 ? std::max(.01f, f.v[f.at(i, j)]) : std::min(-.01f, f.v[f.at(i, j)]); for (int i = 0; i < a.n; ++i) for (int k = 0; k < more; ++k) for (const size_t q : {a.at(i, k), a.at(i, a.n - 1 - k), a.at(k, i), a.at(a.n - 1 - k, i)}) a.v[q] = -f.d;
    measure(a); for (float& v : a.v) v += ring; measure(a); Sheet o = f; for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) o.v[o.at(i, j)] = a.v[a.at(i + more, j + more)] - ring; return o;
}

// ---- thick lines: what an outline, a chain of hills or a valley is drawn with. Lengths: 1 is from the middle of the land to its farthest coast ----
struct Dot { float x, y, r; };
struct Line { std::vector<Dot> p; float soft = .12f, high = 1; bool cut = false; }; // soft: how round it melts into the others; high: how high, for hills; cut: it takes away
inline float inside(const Line& l, float x, float y) // how far inside of it
{
    float best = -9; const size_t n = l.p.size(); if (n == 1) return l.p[0].r - away(x - l.p[0].x, y - l.p[0].y);
    for (size_t k = 0; k + 1 < n; ++k) { const Dot &a = l.p[k], &b = l.p[k + 1]; const float ux = b.x - a.x, uy = b.y - a.y, t = part(((x - a.x) * ux + (y - a.y) * uy) / std::max(1e-9f, ux * ux + uy * uy)); best = std::max(best, mix(a.r, b.r, t) - away(x - a.x - ux * t, y - a.y - uy * t)); } return best;
}
inline float across(const Line& l, float x, float y) // 0 on its middle, 1 at its edge
{
    float best = 9; const size_t n = l.p.size(); if (n == 1) return away(x - l.p[0].x, y - l.p[0].y) / l.p[0].r;
    for (size_t k = 0; k + 1 < n; ++k) { const Dot &a = l.p[k], &b = l.p[k + 1]; const float ux = b.x - a.x, uy = b.y - a.y, t = part(((x - a.x) * ux + (y - a.y) * uy) / std::max(1e-9f, ux * ux + uy * uy)); best = std::min(best, away(x - a.x - ux * t, y - a.y - uy * t) / std::max(1e-4f, mix(a.r, b.r, t))); } return best;
}
inline float outline(const std::vector<Line>& l, float x, float y) { float f = -9; for (const Line& q : l) f = q.cut ? meet(f, -inside(q, x, y), q.soft) : join(f, inside(q, x, y), q.soft); return f; }
inline float reach(const std::vector<Line>& l, float cx, float cy, float way) { const float c = swing4(way), s = swing(way); for (float r = 2.4f; r > .02f; r -= .02f) if (outline(l, cx + c * r, cy + s * r) > 0) return r; return 0; } // how far the land goes from there in this direction
inline Line path(Dice& d, float x, float y, float way, float length, float r0, float r1, int n, float bend) // a line that wanders: way in turns, bend: how much it turns on its whole length
{
    Line l; float turn = bend * d.in(-1, 1); const float step = length / static_cast<float>(n - 1); for (int i = 0; i < n; ++i) { l.p.push_back({x, y, mix(r0, r1, static_cast<float>(i) / static_cast<float>(n - 1))}); const float w = way + turn * (static_cast<float>(i) / static_cast<float>(n - 1) - .3f) + bend * .15f * d.in(-1, 1); x += swing4(w) * step; y += swing(w) * step; } return l;
}

// ---- rain ----
struct Rain
{
    int n = 0; float d = 1; std::vector<float> h, up, hard, stand; std::vector<uint8_t> land; // up: how quickly the land rises; hard: how badly water digs into it; stand: how steep it can stand, 1 is usual; land: 0 = sea, where all water ends
    std::vector<int> to, first, from, order, spare, mine; std::vector<float> way, water, was;
    void size(int m, float half) { n = m; d = 2 * half / static_cast<float>(m); const size_t k = static_cast<size_t>(m) * static_cast<size_t>(m); h.assign(k, 0); up.assign(k, 0); hard.assign(k, 1); stand.assign(k, 1); land.assign(k, 0); }
    float top() const { float t = 1e-6f; for (const float z : h) t = std::max(t, z); return t; }
    // time: how long one step is; low, high: how much a slope levels itself out in one step at the foot of the land and at its tops, 0 to 1; steep: metres up for a metre across where stand is 1; digs: how quickly water digs
    void run(int times, float time, float low, float high, float steep, float digs, uint32_t seed)
    {
        const int m = n; const size_t w = static_cast<size_t>(m), all = w * w; to.assign(all, -1); way.resize(all); water.resize(all); order.resize(all); from.resize(all); first.resize(all + 1); const int go[8] = {1, -1, m, -m, m + 1, m - 1, -m + 1, -m - 1};
        constexpr int kT = 61; static thread_local std::vector<std::array<float, 8>> odd; odd.resize(static_cast<size_t>(kT * kT)); // every way down is a little longer or shorter than on squared paper: else all valleys would run along its lines
        for (int i = 0; i < kT * kT; ++i) for (int e = 0; e < 8; ++e) odd[static_cast<size_t>(i)][static_cast<size_t>(e)] = 1 / ((e < 4 ? 1.f : 1.41421356f) * d * (1 + .27f * (2 * chance(i, e, seed) - 1)));
        mine.clear(); for (int y = 1; y + 1 < m; ++y) for (int x = 1; x + 1 < m; ++x) if (land[static_cast<size_t>(y) * w + static_cast<size_t>(x)]) mine.push_back(y * m + x);
        for (int t = 0; t < times; ++t) {
            float top_ = 1e-6f; std::fill(first.begin(), first.end(), 0);
            for (const int i : mine) { const size_t k = static_cast<size_t>(i); const std::array<float, 8>& o = odd[static_cast<size_t>(i / m % kT * kT + i % m % kT)]; const float z = h[k]; top_ = std::max(top_, z); float best = 0, f = 1; int q = i; for (size_t e = 0; e < 8; ++e) { const float s = (z - h[static_cast<size_t>(i + go[e])]) * o[e]; if (s > best) { best = s; q = i + go[e]; f = o[e]; } } to[k] = q; way[k] = f; if (q != i) ++first[static_cast<size_t>(q) + 1]; }
            for (size_t i = 0; i < all; ++i) first[i + 1] += first[i]; spare.assign(first.begin(), first.end() - 1); for (const int i : mine) if (const int q = to[static_cast<size_t>(i)]; q != i) from[static_cast<size_t>(spare[static_cast<size_t>(q)]++)] = i; // who flows into whom
            size_t end_ = 0; spare.clear(); const auto follow = [&](int start) { spare.push_back(start); while (!spare.empty()) { const int i = spare.back(); spare.pop_back(); order[end_++] = i; for (int e = first[static_cast<size_t>(i)]; e < first[static_cast<size_t>(i) + 1]; ++e) spare.push_back(from[static_cast<size_t>(e)]); } }; // from the sea upwards, stream by stream
            for (size_t i = 0; i < all; ++i) if (!land[i]) { if (first[i + 1] > first[i]) follow(static_cast<int>(i)); } else if (to[i] == static_cast<int>(i)) follow(static_cast<int>(i));
            for (size_t q = 0; q < end_; ++q) water[static_cast<size_t>(order[q])] = d * d; for (size_t q = end_; q-- > 0;) { const size_t i = static_cast<size_t>(order[q]); if (const int r = to[i]; r >= 0 && r != static_cast<int>(i)) water[static_cast<size_t>(r)] += water[i]; }
            for (size_t q = 0; q < end_; ++q) { const size_t i = static_cast<size_t>(order[q]); if (!land[i]) continue; const size_t r = static_cast<size_t>(to[i]); if (r == i) { h[i] += time * up[i]; continue; } const float f = digs * time * std::sqrt(water[i]) * way[i] / hard[i]; h[i] = std::min((h[i] + time * up[i] + f * h[r]) / (1 + f), h[r] + steep * stand[i] / way[i]); }
            if (low > 0 || high > 0) { was = h; for (const int i : mine) { const size_t q = static_cast<size_t>(i); const float a = 1 - std::min(1.f, was[q] / top_ * 1.25f); h[q] = was[q] + (high + (low - high) * a * a) * ((was[q - 1] + was[q + 1] + was[q - w] + was[q + w]) * .25f - was[q]); } }
        }
    }
};

// ---- what the styles are made of ----
struct Recipe
{
    std::vector<Line> land, hill, valley, table, river; // the outline; where it rises; valleys with a flat floor; table mountains (high: 1 is the highest top); arms of the sea that wind through the plain
    float high = 90, steep = 1, foot = .8f, low = .4f, top = .12f; // the highest top in metres; how steep the rock can stand, and how much of that at the foot of the hills; how round the slopes are at the foot and at the top
    float ext = .16f, drawn = 1, rag = .07f, cut = 0;   // the rain falls on land that reaches so much farther out; how much the coast keeps to the drawn line and how much it follows the valleys; how frayed it is besides; how much of the stormy side the sea has taken
    float arc = .10f, sandy = .6f, way = 0, wild = 0;   // how large the round beaches are; how much of the coast is sand; the side the storms come from, in turns, and how much of it is cliff
    float flat = .45f, toe = .07f;                      // so much of the land is plain; how softly the hills rise out of it, of the highest top
    float level = 4.4f, rise = .010f, waves = 1.2f, tilt = 0; // the plain: how high it begins, how much it rises inland, how uneven it is; how much higher it lies on the stormy side, in metres
    float bank = 0, bank_deep = 3, beach = 34;          // shallow water between islands and in bays: how far it reaches, how deep it is; how wide the beaches are, in metres
    float dunes = 0, crater = 0, cx = 0, cy = 0;        // metres; the crater's radius; where the volcano's middle is
    float still = .10f, uneven = .45f;                  // how much rises where nothing was drawn; how unevenly the hills rise
    int rock = 1, degrees = 38; bool lake = false; float wood = .5f, bare = 0; // wood: how much forest, 0 to 1; bare: sand instead of grass
};
inline void bites(std::vector<Line>& land, Dice& d, int bays, int capes, float big, float skip = 9, float wide = 0) // bays and headlands, no two of one size and never evenly spread
{
    float a = d.next(); for (int i = 0; i < bays + capes; ++i) {
        a += d.in(.13f, .37f); a -= static_cast<float>(down(a)); float off = a - skip; off -= static_cast<float>(down(off + .5f)); if (std::fabs(off) < wide) a += 2 * wide;
        const bool cape = i >= bays; const float s = big * (i == 0 || i == bays ? d.in(.9f, 1.15f) : d.in(.35f, .75f)), e = reach(land, 0, 0, a), c = swing4(a), q = swing(a), b = d.in(-.14f, .14f), c2 = swing4(a + b), q2 = swing(a + b), x = c * e, y = q * e; if (e <= .05f) continue; Line l; const auto u = d.some<3>();
        if (cape) { l.p = {{x - c * s * .35f, y - q * s * .35f, s * mix(.34f, .46f, u[0])}, {x + c2 * s * .30f, y + q2 * s * .30f, s * mix(.22f, .32f, u[1])}, {x + c2 * s * .30f + swing4(a + 2.3f * b) * s * .5f, y + q2 * s * .30f + swing(a + 2.3f * b) * s * .5f, s * mix(.10f, .20f, u[2])}}; l.soft = .16f; }
        else { l.p = {{x + c * s * .5f, y + q * s * .5f, s * mix(.42f, .60f, u[0])}, {x - c2 * s * .25f, y - q2 * s * .25f, s * mix(.34f, .48f, u[1])}, {x - c2 * s * .25f - swing4(a + 1.8f * b) * s * .30f, y - q2 * s * .25f - swing(a + 1.8f * b) * s * .30f, s * mix(.16f, .30f, u[2])}}; l.soft = .10f; l.cut = true; }
        land.push_back(l); }
}
inline Recipe recipe(const Wish& w)
{
    Recipe r; Dice d{lot(static_cast<int>(w.seed), w.style, 4711u)}; const float turn = d.next(), km = kReach[w.size] / 1000, grow = power(km, .62f), up = mix(.45f, 1.55f, w.high); const float c = swing4(turn), s = swing(turn); r.wood = w.wood;
    const auto at = [&](float x, float y, float q) { return Dot{x * c - y * s, x * s + y * c, q}; }; // the whole plan is turned: every direction is as good as another
    switch (w.style) {
    case Tropical: { // a bow round a lagoon, soft hills of grass behind it, sandy islets before it
        const float bend_ = d.in(.30f, .72f), fat = d.in(.27f, .36f); Line b; for (int i = 0; i < 5; ++i) { const float t = static_cast<float>(i) / 2 - 1; const auto u = d.some<2>(); b.p.push_back(at(t * .70f, bend_ * t * t - bend_ * .4f + mix(-.07f, .07f, u[1]), fat * (1.12f - .45f * t * t) + mix(-.06f, .06f, u[0]))); } r.land.push_back(b); { const int capes = d.pick(1, 2), bays = d.pick(1, 2); bites(r.land, d, bays, capes, .30f, turn + .25f, .12f); }
        const float side = d.side(), o = -bend_ * .45f; Line h; h.p = {at(-.60f * side, o + bend_ * .30f, .26f), at(-.15f * side, o - .05f, .34f), at(.30f * side, o, .28f)}; h.high = .45f; r.hill.push_back(h); for (int i = 0, many = d.pick(3, 4); i < many; ++i) { const float t = -.62f + 1.24f * (static_cast<float>(i) + d.in(.15f, .85f)) / static_cast<float>(many); const auto u = d.some<2>(); h.p = {at(t, o + bend_ * .8f * t * t + mix(-.10f, .06f, u[1]), mix(.24f, .36f, u[0]))}; h.high = i == many / 2 ? 1 : d.in(.35f, .9f); r.hill.push_back(h); } // a low ridge with round tops on it
        for (int i = d.pick(2, 4); i > 0; --i) { const float x = d.in(-.50f, .50f), y = d.in(.36f, .60f) + .25f * bend_ * x * x, z = d.in(.04f, .085f); const auto u = d.some<3>(); Line q; q.p = {at(x, y, z), at(x + mix(-.10f, .10f, u[2]), y + mix(-.06f, .06f, u[1]), z * mix(.5f, .9f, u[0]))}; q.soft = .03f; r.land.push_back(q); }
        r.high = 90 * grow * up; r.steep = .60f; r.foot = .7f; r.low = .8f; r.top = .6f; r.arc = .11f; r.sandy = .88f; r.way = turn - .25f; r.wild = .55f; r.bank = .30f; r.bank_deep = 1.9f; r.flat = .60f; r.toe = .12f; r.beach = 36; r.uneven = .7f; r.rock = 1; break; }
    case Mountain: { // a mountain on the stormy side with cliffs below it, a wide green plain on the other
        const auto u = d.some<6>(); Line b; b.p = {at(-.45f, mix(-.14f, .14f, u[1]), mix(.40f, .50f, u[0])), at(.02f, mix(-.10f, .10f, u[3]), mix(.46f, .56f, u[2])), at(.45f, mix(-.18f, .18f, u[5]), mix(.32f, .44f, u[4]))}; r.land.push_back(b); { const int capes = d.pick(1, 2), bays = d.pick(2, 3); bites(r.land, d, bays, capes, .32f); }
        const float ox = -.24f, oy = d.in(-.10f, .10f); const int kind = d.pick(0, 2); Line h;
        if (kind == 0) { const int arms = d.pick(2, 4); h.p = {at(ox, oy, .46f)}; h.high = 1; r.hill.push_back(h); float a = d.next(); for (int i = 0; i < arms; ++i) { const float l = i ? d.in(.28f, .60f) : .72f, a2 = a + d.in(-.10f, .10f); h.p = {at(ox, oy, .22f), at(ox + swing4(a) * l * .5f, oy + swing(a) * l * .5f, .20f), at(ox + swing4(a) * l * .5f + swing4(a2) * l * .5f, oy + swing(a) * l * .5f + swing(a2) * l * .5f, .14f)}; h.high = d.in(.40f, .75f); r.hill.push_back(h); a += d.in(.55f, 1.45f) / static_cast<float>(arms); } }
        else if (kind == 1) { const float t = d.in(-.09f, .09f) + .25f, l = d.in(.42f, .56f); const auto v = d.some<2>(); h.p = {at(ox - swing4(t) * l, oy - swing(t) * l, .24f), at(ox - swing4(t) * l * .3f + mix(-.08f, .08f, v[0]), oy - swing(t) * l * .3f, .42f), at(ox + swing4(t) * l * .35f + mix(-.08f, .08f, v[1]), oy + swing(t) * l * .35f, .38f), at(ox + swing4(t) * l, oy + swing(t) * l, .22f)}; r.hill.push_back(h); for (int i = 0; i < 3; ++i) { const float q = d.in(-.8f, .8f) * l; const auto e = d.some<2>(); h.p = {at(ox + swing4(t) * q, oy + swing(t) * q, .20f), at(ox + swing4(t) * q + mix(.24f, .44f, e[1]), oy + swing(t) * q + mix(-.12f, .12f, e[0]), .13f)}; h.high = d.in(.4f, .7f); r.hill.push_back(h); } }
        else { const int many = d.pick(3, 5); const float a0 = d.next(); for (int i = 0; i < many; ++i) { const float a = a0 + static_cast<float>(i) * .3819f, q = i ? d.in(.18f, .36f) : .04f; h.p = {at(ox + swing4(a) * q, oy + swing(a) * q, d.in(.34f, .46f))}; h.high = i ? d.in(.5f, .9f) : 1; r.hill.push_back(h); } }
        r.high = std::min(kHighest[w.size] - 15, 250 * grow * up); r.steep = 1.25f; r.foot = .50f; r.low = .34f; r.top = .06f; r.arc = .075f; r.sandy = .66f; r.way = turn + .5f; r.wild = 1; r.cut = .10f; r.tilt = 14 * km; r.rock = d.luck(.7f) ? 1 : d.luck(.5f) ? 0 : 5; r.flat = .38f; r.toe = .06f; r.uneven = 1.1f; break; }
    case Volcano: { // a cone with a crater, old lava that reaches into the sea, a green foot
        const float ox = d.in(-.10f, .10f), oy = d.in(-.10f, .10f); r.land.push_back({{{ox, oy, d.in(.60f, .68f)}}, .12f, 1, false}); for (int i = d.pick(3, 5); i > 0; --i) { const float a = d.next(), q = d.in(.55f, .74f); r.land.push_back({{{ox + swing4(a) * q, oy + swing(a) * q, d.in(.14f, .28f)}}, .2f, 1, false}); } bites(r.land, d, d.pick(1, 3), 0, .30f);
        r.cx = ox + d.in(-.10f, .10f); r.cy = oy + d.in(-.10f, .10f); Line h; h.p = {{r.cx, r.cy, .74f}}; r.hill.push_back(h); for (int i = d.pick(1, 3); i > 0; --i) { const float a = d.next(), q = d.in(.44f, .58f); h.p = {{r.cx + swing4(a) * q, r.cy + swing(a) * q, d.in(.10f, .15f)}}; h.high = d.in(.10f, .18f); r.hill.push_back(h); }
        r.crater = d.in(.11f, .15f); r.high = std::min(kHighest[w.size] - 60, 290 * grow * up); r.steep = 1.0f; r.low = .22f; r.top = .06f; r.drawn = 4; r.arc = .07f; r.sandy = .62f; r.way = d.next(); r.wild = .7f; r.rock = 3; r.degrees = 34; r.flat = .36f; r.uneven = .3f; break; }
    case Chain: { // a handful of islands, close enough for bridges, with shallow water between them
        const size_t many = static_cast<size_t>(d.pick(4, 8)); std::vector<Dot> l; { const auto u = d.some<3>(); l.push_back({mix(-.45f, .45f, u[0]), mix(-.15f, .15f, u[1]), mix(.32f, .42f, u[2])}); } float all = l[0].r * l[0].r; for (int t = 0; t < 400 && (l.size() < many || (all < .30f && l.size() < 9)); ++t) { // each new one beside one that is there already
            const Dot q = l[static_cast<size_t>(d.pick(0, static_cast<int>(l.size()) - 1))]; const float u = d.next(), r1 = .130f + .18f * u * u + (l.size() == 1 ? .08f : 0), a = d.next(), far_ = q.r + r1 + d.in(.07f, .12f), x = q.x + swing4(a) * far_, y = q.y + swing(a) * far_ * .8f; if (std::fabs(y) + r1 > .66f || std::fabs(x) + r1 > .90f) continue; if (std::all_of(l.begin(), l.end(), [&](const Dot& o) { return away(x - o.x, y - o.y) > r1 + o.r + .055f; })) l.push_back({x, y, r1}), all += r1 * r1; }
        for (size_t i = 0; i < l.size(); ++i) { const Dot q = l[i]; const float a = d.next(), e = q.r * d.in(.35f, .75f), f = q.r - e * .42f; Line b; b.p = {at(q.x - swing4(a) * e * .5f, q.y - swing(a) * e * .5f, f), at(q.x + swing4(a) * e * .5f, q.y + swing(a) * e * .5f, f * d.in(.65f, .95f))}; b.soft = .010f; r.land.push_back(b); if (q.r > .15f && d.luck(.7f)) { const float g = d.next(), z = q.r * d.in(.30f, .48f); Line c_; c_.p = {at(q.x + swing4(g) * q.r * 1.1f, q.y + swing(g) * q.r * 1.1f, z), at(q.x + swing4(g) * q.r * .75f, q.y + swing(g) * q.r * .75f, z * .7f)}; c_.cut = true; c_.soft = .05f; r.land.push_back(c_); }
            Line h; const float o = d.next(), aside = i == 0 ? .28f : .36f; h.p = {at(q.x + swing4(o) * q.r * aside, q.y + swing(o) * q.r * aside, q.r * d.in(.62f, .82f))}; h.high = i == 0 ? 1 : d.in(.30f, .85f) * (q.r > .19f ? 1 : .5f); if (i == 0 || d.luck(q.r > .19f ? .8f : .4f)) r.hill.push_back(h); } // most of the small ones are flat: there is little room on them
        r.high = 82 * grow * up; r.steep = .80f; r.low = .6f; r.top = .3f; r.ext = .05f; r.drawn = 3; r.arc = .05f; r.rag = .035f; r.sandy = .74f; r.way = turn - .25f; r.wild = .7f; r.bank = .20f; r.bank_deep = 2.4f; r.level = 3.7f; r.flat = .55f; r.toe = .12f; r.beach = 20; break; }
    case Bay: { // a horseshoe round a harbour
        const float open_ = d.in(.09f, .15f), rr = .62f; const int n = 9; Line b, h; const float back = d.in(.32f, .68f), wave = d.in(-.5f, .5f); for (int i = 0; i < n; ++i) { const float t = static_cast<float>(i) / static_cast<float>(n - 1), a = open_ + t * (1 - 2 * open_), q = rr * (1 + .13f * swing(t * 1.5f + wave)), fat = .15f + .17f * ease(1 - std::fabs(t - back) / .55f) + d.in(-.035f, .035f); b.p.push_back(at(swing4(a) * q, swing(a) * q * .92f, fat)); if (i > 1 && i < n - 2) h.p.push_back(at(swing4(a) * (q + .06f), swing(a) * (q + .06f) * .92f, fat * 1.10f)); } b.soft = .1f; r.land.push_back(b); r.hill.push_back(h);
        if (d.luck(.65f)) { const float q = d.in(-.10f, .22f); const auto u = d.some<5>(); Line i; i.p = {at(q, mix(-.14f, .14f, u[1]), mix(.05f, .085f, u[0])), at(q + mix(-.08f, .08f, u[4]), mix(-.12f, .12f, u[3]), mix(.04f, .06f, u[2]))}; i.soft = .03f; r.land.push_back(i); }
        r.high = 130 * grow * up; r.steep = 1.0f; r.foot = .55f; r.low = .45f; r.top = .16f; r.ext = .12f; r.drawn = 1.5f; r.cut = .04f; r.arc = .09f; r.sandy = .74f; r.way = turn + .5f; r.wild = .9f; r.bank = .10f; r.bank_deep = 4.5f; r.rock = 1; r.flat = .53f; r.uneven = 1.1f; break; }
    case Green: { // wide and even, low hills only at the rim, and an arm of the sea or a lake
        const auto u = d.some<6>(); Line b; b.p = {at(-.48f, mix(-.18f, .18f, u[1]), mix(.40f, .52f, u[0])), at(.0f, mix(-.14f, .14f, u[3]), mix(.50f, .60f, u[2])), at(.48f, mix(-.18f, .18f, u[5]), mix(.38f, .50f, u[4]))}; r.land.push_back(b); { const int capes = d.pick(1, 2), bays = d.pick(2, 4); bites(r.land, d, bays, capes, .36f); }
        const int many = d.pick(2, 4); float a = d.next(); for (int i = 0; i < many; ++i) { const float top = i ? d.in(.45f, .85f) : 1; float g = a + d.in(-.02f, .02f); for (int k = d.pick(2, 4); k > 0; --k) { const float e = reach(r.land, 0, 0, g), q = e * d.in(.68f, .92f), z = d.in(.13f, .25f); Line h; h.p = {{swing4(g) * q, swing(g) * q, z}}; h.high = top * d.in(.45f, 1.f); r.hill.push_back(h); g += d.in(.035f, .075f); } a += d.in(.75f, 1.25f) / static_cast<float>(many); }
        r.lake = d.luck(.5f); if (!r.lake) { const float g = a + d.in(-.08f, .08f), e = reach(r.land, 0, 0, g); r.river.push_back(path(d, swing4(g) * (e + .12f), swing(g) * (e + .12f), g + .5f, e * d.in(1.0f, 1.3f), .030f, .021f, 8, .45f)); }
        r.high = 54 * grow * up; r.steep = .6f; r.low = .7f; r.top = .5f; r.arc = .13f; r.sandy = .78f; r.way = d.next(); r.wild = .6f; r.level = 4.8f; r.rise = .008f; r.waves = 1.5f; r.flat = .88f; r.toe = .15f; r.still = .16f; r.beach = 40; r.rock = 1; break; }
    case Desert: { // golden sand, table mountains, dunes that wander, a green place round a pond
        const auto v = d.some<8>(); Line b; b.p = {at(-.55f, mix(-.18f, .18f, v[1]), mix(.32f, .44f, v[0])), at(-.08f, mix(-.12f, .12f, v[3]), mix(.42f, .52f, v[2])), at(.30f, mix(-.12f, .12f, v[5]), mix(.40f, .50f, v[4])), at(.60f, mix(-.18f, .18f, v[7]), mix(.26f, .38f, v[6]))}; r.land.push_back(b); { const int capes = d.pick(1, 2), bays = d.pick(2, 3); bites(r.land, d, bays, capes, .32f); }
        const float side = d.side(); const int many = d.pick(3, 5); for (int i = 0; i < many; ++i) { const float x = side * (-.52f + .30f * static_cast<float>(i) * d.in(.8f, 1.1f)), y = d.in(-.24f, .24f), a = d.next() * .5f, u = d.next(), z = i ? .040f + .085f * u : d.in(.115f, .165f), l = z * d.in(.15f, i ? 1.9f : 1.2f); const auto o = d.some<6>(); Line t; t.p = {at(x - swing4(a) * l, y - swing(a) * l, z), at(x + mix(-.03f, .03f, o[2]), y + mix(-.03f, .03f, o[1]), z * mix(.8f, 1.15f, o[0])), at(x + swing4(a) * l + mix(-.05f, .05f, o[5]), y + swing(a) * l + mix(-.05f, .05f, o[4]), z * mix(.55f, 1.f, o[3]))}; t.high = i ? d.in(.5f, .9f) : 1; r.table.push_back(t); }
        r.high = 96 * grow * up; r.steep = 1.1f; r.arc = .12f; r.sandy = .82f; r.way = d.next(); r.wild = .8f; r.level = 4.8f; r.rise = .012f; r.waves = 1.4f; r.dunes = 14 * mix(.8f, 1.2f, w.high) * power(km, .25f); r.rock = 2; r.degrees = 40; r.lake = true; r.flat = 1; r.still = .5f; r.bare = 1; r.beach = 44; break; }
    default: { // Fjords: high, green, flat on top, and the sea reaches far into it
        const auto w6 = d.some<6>(); Line b; b.p = {at(-.52f, mix(-.10f, .10f, w6[1]), mix(.40f, .50f, w6[0])), at(.0f, mix(-.10f, .10f, w6[3]), mix(.46f, .56f, w6[2])), at(.52f, mix(-.10f, .10f, w6[5]), mix(.38f, .48f, w6[4]))}; r.land.push_back(b); bites(r.land, d, 0, d.pick(1, 2), .24f);
        const int many = d.pick(2, 3), back = d.pick(1, many - 1), skip = d.pick(0, many - 2); const float side = d.side(), room = 1.36f / static_cast<float>(many); std::vector<Line> cuts; for (int i = 0; i < many + back; ++i) { const bool other = i >= many; const float s1 = other ? -side : side, x = -.68f + room * (static_cast<float>(other ? skip + i - many + 1 : i) + (other ? 0 : .5f) + d.in(-.12f, .12f)); float y = 1.1f; for (; y > .1f; y -= .02f) { const Dot q = at(x, s1 * y, 0); if (outline(r.land, q.x, q.y) > 0) break; } // here is the coast
            const float l = (y + d.in(-.02f, .20f)) * (other ? .55f : 1); const auto g2 = d.some<2>(); Line f = path(d, 0, 0, 0, l + .12f, mix(.070f, .095f, g2[1]), mix(.036f, .046f, g2[0]), 7, .24f); const auto put = [&](Dot& q) { const float u = q.x - .12f, v = q.y; q = at(x + v, s1 * (y - u), q.r); }; Line v; { const Dot e = f.p.back(), e2 = f.p[f.p.size() - 2]; const float g = bearing(e.y - e2.y, e.x - e2.x); v = path(d, e.x - .03f, e.y, g, d.in(.14f, .22f), .058f, .030f, 3, .15f); } if (!other && many < 3 && d.luck(.75f)) { const Dot e = f.p[3]; const float long_ = d.in(.16f, .28f), to_ = d.side(), much = d.in(.10f, .16f); Line o = path(d, e.x, e.y, to_ * much, long_, .045f, .030f, 3, .1f); for (Dot& q : o.p) put(q); o.cut = true; o.soft = .04f; cuts.push_back(o); }
            for (Dot& q : f.p) put(q); for (Dot& q : v.p) put(q); f.cut = true; f.soft = .04f; cuts.push_back(f); r.valley.push_back(v); } r.land.insert(r.land.end(), cuts.begin(), cuts.end());
        for (int i = 0; i < 4; ++i) { const auto u = d.some<3>(); Line h; h.p = {at(-.6f + .4f * static_cast<float>(i) + mix(-.08f, .08f, u[2]), mix(-.25f, .25f, u[1]), mix(.30f, .42f, u[0]))}; h.high = d.in(.5f, 1.f); r.hill.push_back(h); }
        r.high = 115 * grow * up; r.steep = 1.1f; r.foot = .6f; r.low = .45f; r.top = .3f; r.drawn = 9; r.rag = .028f; r.arc = .04f; r.sandy = .10f; r.way = turn; r.wild = 1; r.rock = 0; r.degrees = 40; r.flat = .55f; r.level = 92 * grow * up; r.waves = 5; r.rise = .012f; r.toe = .15f; r.uneven = .6f; break; }
    }
    r.beach *= power(km, km < 1 ? .6f : .35f); if (km < 1) r.flat = std::min(1.f, r.flat + .08f); /* on a small island every metre counts */ r.arc *= mix(1.7f, .35f, w.ragged); r.wild *= mix(.75f, 1.25f, w.ragged); return r;
}

// ---- the plan: all that is known about a place, on a coarse square ----
struct Plan
{
    Sheet drawn, coast, shallow, sand, lift, hard, valley, table, river, dune, x, y; std::vector<Sheet> tables; // drawn: the outline as the lines say; coast, valley, table, river: metres inside of them; tables: the same for each table mountain; x, y: where on the drawing this place lies, 1 = the farthest coast
    template <class F> void each(const F& f) { for (Sheet* s : {&drawn, &coast, &shallow, &sand, &lift, &hard, &valley, &table, &river, &dune, &x, &y}) if (s->n) f(*s); for (Sheet& s : tables) f(s); }
};
constexpr int kPlan = 256;
inline void clean(Sheet& f, float least, float hole) // specks of land that nobody drew go away, and puddles fill up. least, hole: square metres
{
    const int n = f.n; std::vector<uint8_t> seen(f.v.size(), 0); std::vector<int> todo; for (size_t i = 0; i < f.v.size(); ++i) {
        if (seen[i]) continue; const bool land = f.v[i] > 0; todo.assign(1, static_cast<int>(i)); seen[i] = 1; bool edge = false; const auto go = [&](int p) { if (!seen[static_cast<size_t>(p)] && (f.v[static_cast<size_t>(p)] > 0) == land) seen[static_cast<size_t>(p)] = 1, todo.push_back(p); };
        for (size_t k = 0; k < todo.size(); ++k) { const int q = todo[k], x = q % n, y = q / n; edge = edge || !x || !y || x == n - 1 || y == n - 1; if (x) go(q - 1); if (x + 1 < n) go(q + 1); if (y) go(q - n); if (y + 1 < n) go(q + n); }
        const float area = static_cast<float>(todo.size()) * f.d * f.d; if (land ? area < least : !edge && area < hole) for (const int q : todo) f.v[static_cast<size_t>(q)] = land ? -.5f * f.d : .5f * f.d; }
}
template <class F> void draw(Sheet& s, float half, const F& f) { s.make(kPlan, half); for (int j = 0; j < kPlan; ++j) for (int i = 0; i < kPlan; ++i) { const size_t k = s.at(i, j); s.v[k] = f(k, s.x(i), s.x(j)); } }
inline Plan plan(const Wish& w, const Recipe& r, uint32_t seed) // before the rain
{
    Plan p; const float half = static_cast<float>(kHalf[w.size]), R = kReach[w.size], rag = r.rag * (.15f + 1.3f * w.ragged + 2.4f * w.ragged * w.ragged);
    const auto drawn = [&](float x, float y) { // the outline, bent and frayed: here more, there less
        const float a = x + .12f * hills(x * 1.35f + 5, y * 1.35f, seed + 1) + .05f * hills(x * 3.7f, y * 3.7f + 9, seed + 2), b = y + .12f * hills(x * 1.35f - 8, y * 1.35f + 3, seed + 3) + .05f * hills(x * 3.7f + 4, y * 3.7f, seed + 4); return outline(r.land, a, b) + rag * (.75f + .7f * hills(x * 1.7f, y * 1.7f, seed + 6)) * rough(x * 3.4f, y * 3.4f, seed + 5, 4, .58f); };
    float x0 = 9, x1 = -9, y0 = 9, y1 = -9; { constexpr int m = 80; for (int j = 0; j < m; ++j) for (int i = 0; i < m; ++i) { const float x = (static_cast<float>(i) + .5f) / m * 4 - 2, y = (static_cast<float>(j) + .5f) / m * 4 - 2; if (drawn(x, y) > 0) x0 = std::min(x0, x), x1 = std::max(x1, x), y0 = std::min(y0, y), y1 = std::max(y1, y); } }
    const float zoom = std::max(.2f, std::max(x1 - x0, y1 - y0) / 1.94f), mx = (x0 + x1) / 2, my = (y0 + y1) / 2, to = zoom / R; // metres to lengths of the drawing
    draw(p.x, half, [&](size_t, float X, float) { return X * to + mx; }); draw(p.y, half, [&](size_t, float, float Y) { return Y * to + my; }); draw(p.drawn, half, [&](size_t k, float, float) { return drawn(p.x.v[k], p.y.v[k]); });
    draw(p.lift, half, [&](size_t k, float, float) { const float x = p.x.v[k], y = p.y.v[k], a = x + .07f * rough(x * 2.6f, y * 2.6f, seed + 13, 2), b = y + .07f * rough(x * 2.6f + 31, y * 2.6f - 7, seed + 14, 2); float u = 0; for (const Line& q : r.hill) if (const float e = across(q, a, b); e < 1) u = join(u, q.high * (1 - e * e) * (1 - e * e), .12f); return u * (1 + r.uneven * rough(x * 3.6f, y * 3.6f, seed + 18, 2)) + r.still * (.5f + .8f * rough(x * 2.9f, y * 2.9f, seed + 17, 2)); });
    draw(p.hard, half, [&](size_t k, float, float) { const float x = p.x.v[k], y = p.y.v[k]; return std::max(.35f, 1 + .45f * rough(x * 5.5f, y * 5.5f, seed + 15, 3) + .25f * p.lift.v[k]); }); return p;
}
inline void bend(Plan& p, Sheet& h, float far, float wide, uint32_t seed) // all of it is pushed to the side a little, here so and there so: water on squared paper likes to run straight along its lines. The land comes back with twice the places
{
    const float half = p.x.half; Sheet bx, by; const auto push = [&](float x, float y) { return far * half * ease((1.f - std::max(std::fabs(x), std::fabs(y)) / half) / .2f); }; draw(bx, half, [&](size_t, float x, float y) { return push(x, y) * hills(x / (wide * half), y / (wide * half), seed); }); draw(by, half, [&](size_t, float x, float y) { return push(x, y) * hills(x / (wide * half) + 71, y / (wide * half) - 23, seed + 1); });
    p.each([&](Sheet& s) { const Sheet was = s; draw(s, half, [&](size_t k, float x, float y) { return was.round(x + bx.v[k], y + by.v[k]); }); });
    const Sheet was = h; h.make(was.n * 2, half); for (int j = 0; j < h.n; ++j) for (int i = 0; i < h.n; ++i) { const float x = h.x(i), y = h.x(j); h.v[h.at(i, j)] = was.round(x + bx.flat(x, y), y + by.flat(x, y)); }
}

// ---- from the plan to the land ----
struct Stand { Wish w; Recipe r; Plan p; Sheet h, calm; uint32_t seed = 0; float big = 1, ox = 0, oy = 0, rim = 0, tables = 0; }; // h: how much the hills stand out of the plain, in metres; calm: the same without its small valleys. big, ox, oy: in the end the land is made a little larger or smaller and moved, so that it has the size that was asked for. rim: how high the crater's rim is
inline float share(std::vector<float>& l, float part_) { if (l.empty()) return 0; const size_t k = std::min(l.size() - 1, static_cast<size_t>(part(part_) * static_cast<float>(l.size()))); std::nth_element(l.begin(), l.begin() + static_cast<ptrdiff_t>(k), l.end()); return l[k]; } // so much of them is smaller than this
inline float cliff(const Stand& s, float x, float y) { return ease((.62f - s.p.sand.flat(x, y)) / .5f); }
inline void coast(Stand& s) // the sea rises over the land: bays are drowned valleys, headlands are ridges. Where the coast is sandy, its bays get round beaches
{
    const Recipe& r = s.r; Plan& p = s.p; const float half = p.x.half, R = kReach[s.w.size], wx = swing4(r.way), wy = swing(r.way); float top = 1e-6f; for (const float v : s.h.v) top = std::max(top, v); const auto storm = [&](float x, float y) { return r.wild * ease((x * wx + y * wy) / (.55f * R) - .15f); };
    size_t want = 0; for (const float v : p.drawn.v) want += v > 0; draw(p.coast, half, [&](size_t k, float x, float y) { const float h = s.h.flat(x, y), f = p.drawn.v[k]; return f < -r.ext ? -9.f : std::min(h / top, .5f) + r.drawn * (std::min(f, .25f) - r.cut * storm(x, y)); }); std::vector<float> l = p.coast.v; const float line = share(l, 1 - static_cast<float>(want) / static_cast<float>(l.size())); // as much land as was drawn, but where the valleys want it
    for (float& v : p.coast.v) v -= line; const float speck = (s.w.style == Chain || s.w.style == Tropical ? .0012f : .004f) * R * R; clean(p.coast, speck, 1e12f); measure(p.coast);
    const Sheet full = filled(p.coast, r.arc * R);
    draw(p.sand, half, [&](size_t k, float x, float y) { // bays gather sand, headlands and the stormy side lose it, and so does the foot of a mountain
        const float bay = part((full.v[k] - p.coast.v[k]) / (.10f * R)), spur = ease(s.h.flat(x, y) / top * 3 - .25f); return ease((r.sandy - storm(x, y) + .30f * bay - .5f * spur * (1.1f - r.sandy) + .42f * rough(x / R * 2.6f, y / R * 2.6f, s.seed + 7, 2) - .28f) / .44f); });
    for (size_t k = 0; k < full.v.size(); ++k) p.coast.v[k] = mix(p.coast.v[k], std::max(p.coast.v[k], full.v[k]), p.sand.v[k]);
    const float thin = .020f * R; for (float& v : p.coast.v) v -= thin; measure(p.coast); for (float& v : p.coast.v) v += thin; p.coast = filled(p.coast, 15); clean(p.coast, speck, 1e12f); measure(p.coast); // points too thin to stand on go, and arms of the sea too narrow for a boat fill up
    if (r.bank > 0) { p.shallow = filled(p.coast, r.bank * R); measure(p.shallow); }
    const float to = p.x.v[p.x.at(kPlan - 1, kPlan / 2)] - p.x.v[p.x.at(0, kPlan / 2)], m = p.x.d * (kPlan - 1) / std::max(1e-6f, std::fabs(to)); // metres in a length of the drawing
    const auto lines = [&](Sheet& q, const std::vector<Line>& all, float frayed, float winds = 0) { draw(q, half, [&](size_t k, float, float) { const float x = p.x.v[k], y = p.y.v[k], a = x + frayed * hills(x * 3.1f, y * 3.1f, s.seed + 11) + winds * hills(x * 5.7f, y * 5.7f, s.seed + 19), b = y + frayed * hills(x * 3.1f + 7, y * 3.1f, s.seed + 12) + winds * hills(x * 5.7f, y * 5.7f + 5, s.seed + 20); float f = -9; for (const Line& e : all) f = join(f, inside(e, a, b), .04f); return f * m; }); };
    if (!r.valley.empty()) lines(p.valley, r.valley, .05f); if (!r.river.empty()) lines(p.river, r.river, .10f, .050f); if (!r.table.empty()) { lines(p.table, r.table, .05f); p.tables.resize(r.table.size()); for (size_t k = 0; k < r.table.size(); ++k) lines(p.tables[k], {r.table[k]}, .05f); }
    if (r.dunes > 0) draw(p.dune, half, [&](size_t k, float x, float y) { return ease((rough(x / R * 1.7f, y / R * 1.7f, s.seed + 16, 2) + .16f) / .30f) * ease((p.coast.v[k] - 70) / 90) * (p.table.n ? ease((-p.table.v[k] - 45) / 70) : 1); });
    if (r.crater > 0) { float sum = 0, many = 0; for (int j = 0; j < kPlan; ++j) for (int i = 0; i < kPlan; ++i) { const size_t k = p.x.at(i, j); if (const float q = away(p.x.v[k] - r.cx, p.y.v[k] - r.cy) / r.crater; q > .85f && q < 1.1f) sum += s.h.flat(p.x.x(i), p.x.x(j)), ++many; } s.rim = sum / std::max(1.f, many); }
}
inline void rain(Stand& s, int fine)
{
    const Recipe& r = s.r; Plan& p = s.p; const float half = p.x.half; Rain q; const bool cone = r.crater > 0; float rate = 1, plain = 0; // rate: metres the land comes up in one unit of time where it rises quickest
    const auto lay = [&](int n, int stage) { // the plan and the land so far on a square of n x n places. stage 0: nothing has rained yet; 1: the sea stands low; 2: the sea has come up
        q.size(n, half); Sheet g; g.n = n; g.half = half; g.d = q.d; for (int j = 1; j + 1 < n; ++j) for (int i = 1; i + 1 < n; ++i) {
            const float x = g.x(i), y = g.x(j), in = stage == 2 ? p.coast.flat(x, y) : p.drawn.flat(x, y) + r.ext; if (in <= 0) continue; const size_t k = g.at(i, j); const float lift = p.lift.flat(x, y); q.land[k] = 1; q.hard[k] = p.hard.flat(x, y); q.stand[k] = q.hard[k] * mix(r.foot, 1.12f, part(1.5f * lift)); q.up[k] = cone ? 0 : rate * (.012f + std::max(0.f, lift));
            q.h[k] = stage == 0 ? (cone ? r.high * 1.12f * power(lift, 1.05f) : 2 * lift) + .02f * chance(i, j, s.seed + 31) : stage == 1 ? s.h.v[k] : std::max(0.f, s.h.v[k] - plain) + .012f * in; if (stage) q.h[k] += .01f * chance(i, j, s.seed + 32); } };
    const auto keep = [&] { s.h.make(q.n, half); s.h.v = q.h; }; const auto ground = [&](bool drawn) { std::vector<float> l; for (int j = 0; j < s.h.n; ++j) for (int i = 0; i < s.h.n; ++i) { const float x = s.h.x(i), y = s.h.x(j); if ((drawn ? p.drawn : p.coast).flat(x, y) > 0) l.push_back(s.h.v[s.h.at(i, j)]); } return share(l, r.flat); };
    lay(128, 0); if (cone) q.run(12, .10f, r.low * .1f, r.top * .1f, r.steep * 2, .18f, s.seed); else { q.run(22, .7f, 0, 0, 1e6f, 1, s.seed); keep(); rate = (r.bare > 0 ? .16f * r.high : r.high) / std::max(1e-3f, q.top() - (r.bare > 0 ? 0 : ground(true))); for (float& v : q.h) v *= rate; for (float& v : q.up) v *= rate; q.run(16, .5f, r.low * .10f, r.top * .10f, r.steep, 1, s.seed + 1); } keep(); // first free, to see how high it gets; then in metres, and no slope stays steeper than its rock can stand
    bend(p, s.h, .030f, .42f, s.seed + 41); lay(256, 1); q.run(12, cone ? .06f : .4f, r.low * .35f, r.top * .3f, r.steep * (cone ? 2.f : 1.f), cone ? .25f : 1, s.seed + 50); keep();
    coast(s); plain = ground(false); { std::vector<float> l; size_t all = 0; for (int j = 0; j < s.h.n; ++j) for (int i = 0; i < s.h.n; ++i) { const float in = p.coast.flat(s.h.x(i), s.h.x(j)); all += in > 0; if (in > 1.25f * r.beach + 14) l.push_back(s.h.v[s.h.at(i, j)]); } if (!l.empty()) plain = std::max(plain, share(l, std::min(.85f, (cone || r.steep > 1.2f ? .29f : .33f) * static_cast<float>(all) / static_cast<float>(l.size())))); } // there has to be room behind the beaches
    s.rim -= plain; static constexpr float far_[3] = {.012f, .006f, .003f}, wide_[3] = {.15f, .06f, .025f}; int level = 0;
    for (int n = 512; n <= fine; n *= 2, ++level) { bend(p, s.h, far_[level], wide_[level], s.seed + 43 + 2 * static_cast<uint32_t>(level)); lay(n, 2); q.run(level ? 4 : 6, cone ? .06f : .25f, r.low * .75f, r.top * .7f, r.steep * (cone ? 2.f : 1.f), cone ? .25f : 1, s.seed + 51 + static_cast<uint32_t>(level)); keep(); for (int j = 0; j < n; ++j) for (int i = 0; i < n; ++i) { const size_t k = s.h.at(i, j); s.h.v[k] -= .012f * std::max(0.f, p.coast.flat(s.h.x(i), s.h.x(j))); } plain = 0; }
    { const int k = s.h.n / kPlan; s.calm.make(kPlan, half); for (int j = 0; j < s.h.n; ++j) for (int i = 0; i < s.h.n; ++i) s.calm.v[s.calm.at(i / k, j / k)] += s.h.v[s.h.at(i, j)] / static_cast<float>(k * k); const int times = s.w.size == Small ? 6 : s.w.size == Medium ? 3 : 2; Sheet was; for (int t = 0; t < times; ++t) { was = s.calm; for (int j = 1; j + 1 < kPlan; ++j) for (int i = 1; i + 1 < kPlan; ++i) s.calm.v[s.calm.at(i, j)] = .25f * was.v[was.at(i, j)] + .125f * (was.v[was.at(i - 1, j)] + was.v[was.at(i + 1, j)] + was.v[was.at(i, j - 1)] + was.v[was.at(i, j + 1)]) + .0625f * (was.v[was.at(i - 1, j - 1)] + was.v[was.at(i + 1, j - 1)] + was.v[was.at(i - 1, j + 1)] + was.v[was.at(i + 1, j + 1)]); } }
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f; for (int j = 0; j < kPlan; ++j) for (int i = 0; i < kPlan; ++i) if (p.coast.v[p.coast.at(i, j)] > 0) { const float x = p.coast.x(i), y = p.coast.x(j); x0 = std::min(x0, x); x1 = std::max(x1, x); y0 = std::min(y0, y); y1 = std::max(y1, y); }
    s.ox = (x0 + x1) / 2; s.oy = (y0 + y1) / 2; s.big = std::clamp(1.97f * kReach[s.w.size] / std::max(1.f, std::max(x1 - x0, y1 - y0)), .7f, 1.4f);
}
struct Spot { float z = 0, in = 0, cliff = 0, bare = 0, lava = 0, green = 0; }; // one place: how high, how far from the sea, how much its coast is rock, how much sand lies there (deserts), how much black rock (volcanoes), how close to a river or a green valley
inline float dune(const Stand& s, float X, float Y) // 0 to 1: up the wind's way slowly, down quickly, but never as steep as rock. The crests wind, end and begin again
{
    const float c = swing4(s.r.way), q = swing(s.r.way), l = 96 * power(kReach[s.w.size] / 1000, .25f), v = X * q - Y * c, w = 44 * hills(X / 230, Y / 230, s.seed + 71) + 13 * hills(X / 95, Y / 95, s.seed + 72) + 3 * hills(X / 38, Y / 38, s.seed + 70), u = (X * c + Y * q + w) / l, t = u - static_cast<float>(down(u)), one = t < .62f ? t / .62f : (1 - t) / .38f, row = static_cast<float>(down(u)) * 7.3f; return ease(one) * part(.55f + .75f * hills(v / (1.7f * l) + row, row, s.seed + 73));
}
inline Spot spot(const Stand& s, float X, float Y) // the land at one place, in metres from the middle; its height is over the sea
{
    const Recipe& r = s.r; const Plan& p = s.p; Spot o; const float half = static_cast<float>(kHalf[s.w.size]), rag = mix(.4f, 1.5f, s.w.ragged), x = X / s.big + s.ox, y = Y / s.big + s.oy, cl = o.cliff = cliff(s, x, y); float in = p.coast.round(x, y) * s.big;
    if (std::fabs(in) < 200) { const float k = mix(.30f, 1.f, cl) * rag; in += k * (4.6f * hills(X / 61, Y / 61, s.seed + 61) + 2.3f * hills(X / 26, Y / 26, s.seed + 62) + cl * (2.2f * hills(X / 27, Y / 27, s.seed + 67) + 1.5f * hills(X / 11, Y / 11, s.seed + 63))); } o.in = in;
    if (in < 0) { // the sea bed: a beach goes on softly, a cliff falls into deep water
        const float t = -in, soft = .034f * t + .00115f * std::min(t, 95.f) * std::min(t, 95.f) + std::max(0.f, t - 95) * .2185f, deep = 2.6f * (1 - fade(t / 5)) + .10f * t + .0011f * std::min(t, 90.f) * std::min(t, 90.f) + std::max(0.f, t - 90) * .20f; float z = mix(soft, deep, cl); if (p.shallow.n) { const float b = p.shallow.round(x, y) * s.big, bank = r.bank_deep + 1.1f * rough(X / 95, Y / 95, s.seed + 64, 2) + .010f * t + (b < 30 ? .22f * (30 - b) * ease((30 - b) / 60) : 0); z = meet(z, std::max(.4f, bank), 2); }
        const float left = std::max(0.f, 60 - z); z = left * left / (left + 3) * 1.05f; const float edge = (half - 8 - std::max(std::fabs(X), std::fabs(Y))) / 60; o.z = kFloor + std::min(z, 60.f) * ease(edge); return o;
    }
    const float side = (X * swing4(r.way) + Y * swing(r.way)) / kReach[s.w.size], plain = r.level + r.rise * std::max(0.f, in - 90) + r.waves * rough(X / 260, Y / 260, s.seed + 65, 2) + r.tilt * ease(side * .6f + .4f), calm = std::max(0.f, s.calm.round(x, y)), h = std::max(0.f, mix(calm, s.h.round(x, y), ease((calm - 1 - .015f * r.high) / (5 + .07f * r.high)))), toe = r.toe * r.high; float z = plain + ease(h / 4) * h * h / (h + toe);
    if (r.dunes > 0) { const float k = part(p.dune.flat(x, y)); if (k > 0) z += k * r.dunes * dune(s, X, Y); }
    if (r.crater > 0) { const float cx = p.x.flat(x, y) - r.cx, cy = p.y.flat(x, y) - r.cy, q = away(cx, cy) / r.crater * (1 + .10f * hills(X / 85, Y / 85, s.seed + 78)); if (q < 1.6f) { const float wide = r.crater * s.big / std::max(1e-6f, std::fabs(p.x.v[p.x.at(kPlan / 2 + 1, kPlan / 2)] - p.x.v[p.x.at(kPlan / 2, kPlan / 2)])) * p.x.d, deep = std::min(.55f * wide, .4f * s.rim), floor_ = plain + s.rim - deep; z = meet(z, floor_ + deep * 1.06f * (q < .38f ? 0 : power((q - .38f) / .62f, 1.35f)) + rough(X / 40, Y / 40, s.seed + 79, 2), 3); }
        o.lava = ease((h / std::max(1.f, r.high) - .52f + .30f * rough(X / 120, Y / 120, s.seed + 80, 3)) / .16f); }
    if (p.valley.n) { const float t = p.valley.round(x, y) * s.big + 9 * hills(X / 53, Y / 53, s.seed + 81) + 5 * hills(X / 24, Y / 24, s.seed + 84), low = 4.2f + .012f * in + .5f * rough(X / 90, Y / 90, s.seed + 82, 2); if (t > -260) { const float a = std::max(0.f, -t); z = meet(z, low + .10f * std::min(a, 24.f) + (a > 12 ? 1.08f * (a - 12) * ease((a - 12) / 34) * (1 + .20f * hills(X / 70, Y / 70, s.seed + 85)) : 0), 6); o.green = ease((t + 20) / 25); } }
    const float wide = r.beach * (1 + .35f * hills(X / 280, Y / 280, s.seed + 83)), a = std::max(0.f, in - wide), lie = .054f * std::sqrt(34 / r.beach), sand = lie * std::min(in, wide) + (lie + .016f) * a + .0032f * a * a * (1 + ease((150 - a) / 100) * (.38f * hills(X / 66, Y / 66, s.seed + 86) + .22f * hills(X / 27, Y / 27, s.seed + 87))), rise_ = in * 1.78f * (1 + .16f * hills(X / 34, Y / 34, s.seed + 66)), step_ = 34 + 22 * hills(X / 150, Y / 150, s.seed + 68), broad = 16 * ease(.5f + 1.6f * hills(X / 85, Y / 85, s.seed + 69)), rock = 1.2f + (rise_ < step_ ? rise_ : std::max(step_ + .2f * (rise_ - step_), rise_ - broad)); z = meet(z, mix(sand, rock, cl * cl), mix(1.2f, 3.f, cl));
    if (!p.tables.empty()) { // table mountains: a slope of rubble, a wall with a ledge in it, a flat top. They keep away from the sea, and nothing of the beach's soft slope cuts into them
        const float n = 7 * hills(X / 47, Y / 47, s.seed + 74) + 3.5f * hills(X / 19, Y / 19, s.seed + 75), ledge = 9 + 5 * hills(X / 60, Y / 60, s.seed + 76); float all = 0; for (size_t e = 0; e < p.tables.size(); ++e) {
            const float H = r.table[e].high * r.high, foot = .36f * H, run_ = foot / .52f, up = .34f * H / 1.85f; if (p.tables[e].flat(x, y) * s.big + n < -run_ - 12) continue; const float t = meet(p.tables[e].round(x, y) * s.big, in - run_ - 55, 40) + n; if (t <= -run_) continue;
            const float m = meet(t <= 0 ? foot * power(part(1 + t / run_), 1.6f) : t < up ? foot + 1.85f * t : t < up + ledge ? foot + .34f * H + .14f * (t - up) : foot + .34f * H + .14f * ledge + 1.85f * (t - up - ledge), H + 1.6f * rough(X / 70, Y / 70, s.seed + 77, 2), 5); all = all > .01f && m > .01f ? join(all, m, std::min(6.f, std::min(all, m))) : std::max(all, m); } z += all; }
    if (p.river.n) { const float t = p.river.round(x, y) * s.big; if (t > -90) { const float b = std::max(0.f, -t); z = meet(z, t > 0 ? -std::min(2.6f, .22f * t) : .16f * b + .0045f * b * b, 1.2f); o.green = std::max(o.green, ease(1 - b / 60)); o.in = std::min(o.in, std::max(b, 0.f) + 26); } if (t > 0) { o.z = z; return o; } }
    o.bare = r.bare; o.z = std::max(z, mix(.02f, .3f, cl) * std::min(1.f, in)); return o;
}
inline float land_at(const Stand& s, float X, float Y) { return spot(s, X, Y).z; }
inline Stand stand(const Wish& wish, int fine)
{
    Stand s; s.w = wish; s.w.style = std::clamp(wish.style, 0, Styles - 1); s.w.size = std::clamp(wish.size, 0, Sizes - 1); s.w.high = part(wish.high); s.w.ragged = part(wish.ragged); s.w.wood = part(wish.wood); s.seed = lot(static_cast<int>(s.w.seed), s.w.style, 99u); s.r = recipe(s.w); s.p = plan(s.w, s.r, s.seed); rain(s, fine); return s;
}

// ---- the paint, as the editor's Paint tool mixes it: each main ground has a little of the others in it ----
enum Ground { Sand, Moss, Grass, Leaves }; // golden sand, mossy sand, fresh grass, jungle leaves
namespace paint
{
inline float hashed(int x, int y) { uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + 7u * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 32767.5f - 1; }
inline float bumps(float x, float y) { float s = 0, a = .55f, f = 1.f / 24; for (int k = 0; k < 4; ++k, a *= .55f, f *= 2.1f) { const float u = x * f + 17.f * static_cast<float>(k), v = y * f; const int c = down(u), d = down(v); const float p = u - static_cast<float>(c), q = v - static_cast<float>(d), m = p * p * (3 - 2 * p), n = q * q * (3 - 2 * q); s += a * ((hashed(c, d) * (1 - m) + hashed(c + 1, d) * m) * (1 - n) + (hashed(c, d + 1) * (1 - m) + hashed(c + 1, d + 1) * m) * n); } return s; }
struct Mood { float n, m; }; // how the place feels: the same noise for all four grounds
inline Mood mood(float x, float y) { const float a = bumps(x * .55f + 140, y * .55f - 90), b = bumps(x * 2.2f - 35, y * 2.2f + 610); return {a * .75f + b * .55f, bumps(y * .8f + 77, x * .8f + 303) * .8f - b * .35f}; }
inline void mix_of(int soil, const Mood& q, float much, float* to) // adds this ground with all that grows in it
{
    float s[4] = {0, 0, 0, 0}; const float n = q.n, m = q.m; const auto some = [](float v, float most) { return .6f * std::clamp(v, 0.f, most); };
    if (soil == Leaves) s[Grass] = some(.34f + .9f * n, .85f), s[Moss] = some(.45f * m - .02f, .2f); else if (soil == Grass) s[Leaves] = some(.26f + .8f * n, .75f), s[Moss] = some(.45f * m, .24f); else if (soil == Moss) s[Grass] = some(.28f + .8f * n, .7f), s[Sand] = some(.1f + .7f * m, .45f); else s[Moss] = some(.5f * n - .08f, .22f);
    float all = s[0] + s[1] + s[2] + s[3]; if (all > .92f) { for (float& v : s) v *= .92f / all; all = .92f; } s[soil] = 1 - all; for (int k = 0; k < 4; ++k) to[k] += much * s[k];
}
} // namespace paint

// ---- the finished land ----
struct Lake { float x = 0, y = 0, level = 0, far = 0; std::vector<std::array<int, 4>> water; };  // a place on its floor, how high it stands over the sea, the rectangles of its water (x0, y0, x1, y1), which reach a little into the shore; far: how far from its middle its shore ends
struct Tree { float x, y; int kind; float size; };                                       // kind 0: forest, 1: palms by the beach, 2: what grows by the oasis
struct Look { uint8_t shore = 0, bare = 0, wood = 0, lava = 0; };                        // shore: metres from the sea, 255 at most; bare: how much sand (deserts); wood: how much forest; lava: how much black rock
struct Land
{
    Wish w; int half = 0, n = 0, rock = 1, degrees = 38; // n x n places, 2 m apart; the place (i, j) lies 2 i - half metres to the east and 2 j - half to the north of the middle
    std::vector<float> z; std::vector<Look> look; std::vector<Lake> lakes; int ax = 0, ay = 0; // heights over the sea; ax, ay: here one arrives, on flat ground close to a beach
    float top = 0, area = 0, flat = 0, steepest = 0, coast = 0, beach = 0; // the highest top; square kilometres of land; how much of it is flat enough to build on (under 5 degrees, 2.9 m or more above the sea), 0 to 1; metres up for a metre across; kilometres of coast, and how much of it is beach, 0 to 1
    float at(int i, int j) const { return z[static_cast<size_t>(std::clamp(j, 0, n - 1)) * static_cast<size_t>(n) + static_cast<size_t>(std::clamp(i, 0, n - 1))]; }
    float height(float x, float y) const { const float a = (x + static_cast<float>(half)) * .5f, b = (y + static_cast<float>(half)) * .5f; const int i = down(a), j = down(b); const float u = a - static_cast<float>(i), v = b - static_cast<float>(j); return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v; }
    float metre(int x, int y) const // the height at a whole metre: between two places the land is round, as the editor's brushes leave it
    {
        const int a = x + half, b = y + half, i = a >> 1, j = b >> 1; if (!(a & 1) && !(b & 1)) return at(i, j); const auto line = [](float p, float q, float r, float s) { return (9 * (q + r) - p - s) * .0625f; };
        if (!(b & 1)) return line(at(i - 1, j), at(i, j), at(i + 1, j), at(i + 2, j)); if (!(a & 1)) return line(at(i, j - 1), at(i, j), at(i, j + 1), at(i, j + 2)); float q[4]; for (int k = 0; k < 4; ++k) q[k] = line(at(i - 1, j - 1 + k), at(i, j - 1 + k), at(i + 1, j - 1 + k), at(i + 2, j - 1 + k)); return line(q[0], q[1], q[2], q[3]);
    }
    float slope(int i, int j) const { const float a = at(i + 1, j) - at(i - 1, j), b = at(i, j + 1) - at(i, j - 1); return .25f * away(a, b); }
    const Lake* lake(float x, float y) const { for (const Lake& l : lakes) if (away(x - l.x, y - l.y) < l.far) return &l; return nullptr; }
    float over(float x, float y, float h) const { const Lake* const l = lake(x, y); return l && h < l->level + 6 ? .3f + 3.2f * (h - l->level) : h; } // how high a place counts for the paint: the shore of a lake is narrower than the sea's
    void looks(float x, float y, float* o) const // shore, bare, wood and lava between four places
    {
        const float a = std::clamp((x + static_cast<float>(half)) * .5f, 0.f, static_cast<float>(n) - 1.001f), b = std::clamp((y + static_cast<float>(half)) * .5f, 0.f, static_cast<float>(n) - 1.001f); const int i = static_cast<int>(a), j = static_cast<int>(b); const float u = a - static_cast<float>(i), v = b - static_cast<float>(j), k[4] = {(1 - u) * (1 - v), u * (1 - v), (1 - u) * v, u * v}; const Look* const p = &look[static_cast<size_t>(j) * static_cast<size_t>(n) + static_cast<size_t>(i)]; const Look* const l[4] = {p, p + 1, p + n, p + n + 1}; for (int e = 0; e < 4; ++e) o[e] = 0; for (int e = 0; e < 4; ++e) { o[0] += k[e] * l[e]->shore; o[1] += k[e] * l[e]->bare; o[2] += k[e] * l[e]->wood; o[3] += k[e] * l[e]->lava; }
    }
    uint32_t soil(int x, int y) const // the paint of the metre from (x, y) to (x + 1, y + 1), as in paint.bin: golden sand, mossy sand, fresh grass, how much. 0: none
    {
        const float X = static_cast<float>(x) + .5f, Y = static_cast<float>(y) + .5f, h = height(X, Y); if (h < -2.5f) return 0; float l[4]; looks(X, Y, l); const paint::Mood q = paint::mood(X, Y); const float high_ = over(X, Y, h), n_ = q.n; float s[4] = {0, 0, 0, 0};
        const float dry = ease((high_ - 1.95f + .5f * n_) / .9f) * (1 - part(l[1] / 255 + .5f * n_ * part(l[1] / 100))), wood = ease((l[2] / 255 - .5f + .30f * n_) / .22f + .5f), sandy = 1 - dry, edge = dry * (1 - dry) * 4 * .8f, rest = 1 - edge; // sand, a seam of mossy sand, grass, and leaves where the forest stands
        if (sandy * rest > .004f) paint::mix_of(Sand, q, sandy * rest, s); if (edge > .004f) paint::mix_of(Moss, q, edge, s); const float green = dry * rest; if (green * (1 - wood) > .004f) paint::mix_of(Grass, q, green * (1 - wood), s); if (green * wood > .004f) paint::mix_of(Leaves, q, green * wood, s);
        const float all = std::max(1e-6f, s[0] + s[1] + s[2] + s[3]), much = 255 * ease((h + 2.5f) / 1.5f); const auto byte = [&](float v) { return static_cast<uint32_t>(std::clamp(static_cast<int>(v + .5f), 0, 255)); }; const uint32_t a = byte(255 * s[0] / all), b = std::min(255 - a, byte(255 * s[1] / all)), c = std::min(255 - a - b, byte(255 * s[2] / all)); return byte(much) ? a | b << 8 | c << 16 | byte(much) << 24 : 0;
    }
    uint32_t stone(int x, int y) const // rock that lies there although it is not steep: 0 to 255
    {
        const float X = static_cast<float>(x) + .5f, Y = static_cast<float>(y) + .5f; float l[4]; looks(X, Y, l); if (l[3] < 4) return 0; const paint::Mood q = paint::mood(X * .7f, Y * .7f); return static_cast<uint32_t>(std::clamp(static_cast<int>(255 * ease((l[3] / 255 - .5f + .35f * q.n) / .3f + .5f) + .5f), 0, 255));
    }
    bool rocky(float x, float y) const // is it bare rock there? By the ground's own rule (rock.hpp, by_itself(): how far the land rises over two metres to each side), in sums and products only: the same on every PC
    {
        const float t = static_cast<float>(degrees) / 360, up = 4 * swing(t) / swing4(t), a = height(x + 2, y) - height(x - 2, y), b = height(x, y + 2) - height(x, y - 2); return a * a + b * b > up * up || stone(down(x), down(y)) > 127;
    }
    bool on_rock(float x, float y, float r) const // for a trunk: it needs ground round it, too, a ledge a metre wide is none (the same as with the brushes in the editor, stones.inl)
    {
        if (rocky(x, y)) return true; int k = 0; if (r > 0) for (const float d : {-r, r}) k += rocky(x + d, y) + rocky(x, y + d); return k > 1;
    }
};
inline void tame(std::vector<float>& z, int n, float d, float most) // no place stands higher over another than this slope lets it: the land is only taken away, never added
{
    const size_t w = static_cast<size_t>(n); const float a = most * d, b = a * 1.41421356f; for (size_t j = 0; j < w; ++j) for (size_t i = 0; i < w; ++i) { float v = z[j * w + i]; if (i) v = std::min(v, z[j * w + i - 1] + a); if (j) { const float* const q = &z[(j - 1) * w + i]; v = std::min(v, q[0] + a); if (i) v = std::min(v, q[-1] + b); if (i + 1 < w) v = std::min(v, q[1] + b); } z[j * w + i] = v; }
    for (size_t j = w; j-- > 0;) for (size_t i = w; i-- > 0;) { float v = z[j * w + i]; if (i + 1 < w) v = std::min(v, z[j * w + i + 1] + a); if (j + 1 < w) { const float* const q = &z[(j + 1) * w + i]; v = std::min(v, q[0] + a); if (i) v = std::min(v, q[-1] + b); if (i + 1 < w) v = std::min(v, q[1] + b); } z[j * w + i] = v; }
}
inline float woods(const Stand& s, const Spot& o, float X, float Y, float slope_, float flat_) // how much forest a place wants, 0 to 1: hills more than plains, so that there is room to build; none by the sea and on rock
{
    const Recipe& r = s.r; if (o.z < 3.4f || slope_ > .8f) return 0; const float n = rough(X / 210, Y / 210, s.seed + 91, 3), sea = ease((o.in - mix(r.beach + 10, 8, o.cliff) - 14 * n) / 26);
    if (r.bare > 0) return 0; const float hill = ease((slope_ - .07f) / .16f), high_ = 1 - ease((o.z / std::max(60.f, r.high) - .62f + .25f * n) / .25f) * (r.high > 180 ? 1.f : 0.f); float want = -.62f + 1.15f * r.wood + mix(-.20f * flat_, .62f, hill) + 1.05f * n; if (s.w.style == Fjords) want += .12f; return part(ease(want / .28f + .5f)) * sea * high_ * (1 - ease((slope_ - .62f) / .15f)) * (1 - o.lava) * (1 - .9f * o.green);
}
struct Pond { float x = 0, y = 0, r = 0, c = 1, q = 0; uint32_t seed = 0; bool deep = false; float in(float X, float Y) const { const float dx = X - x, dy = Y - y, u = (dx * c + dy * q) * .80f, v = (dy * c - dx * q) * 1.18f; return r * (1 + .24f * hills(dx / r * 1.3f + 9, dy / r * 1.3f, seed + 1) + .10f * hills(dx / r * 3, dy / r * 3, seed + 2)) - away(u, v); } }; // r: its size, 0: no lake; deep: the hollow is there already (a crater), it only gets water; in: metres from the shore into the lake
inline Pond pond(const Stand& s) // where a lake belongs: on the plain, far from the sea; in a crater its middle
{
    const Recipe& r = s.r; const Plan& p = s.p; Pond o; o.deep = r.crater > 0; if (!r.lake && !(o.deep && chance(5, 5, s.seed) < .6f)) return o; float best = -1e9f; const float R = kReach[s.w.size], to = std::fabs(p.x.v[p.x.at(kPlan / 2 + 1, kPlan / 2)] - p.x.v[p.x.at(kPlan / 2, kPlan / 2)]) / p.x.d; o.seed = s.seed + 98; o.r = o.deep ? .30f * r.crater / std::max(1e-6f, to) * s.big : (r.bare > 0 ? 46 : 82) * power(R / 1000, .6f) * (.85f + .4f * chance(5, 6, s.seed)); const float room = o.r + .70f * r.high + 35; // room: so far from a table mountain's wall its shore does not touch the rubble
    for (int j = 0; j < kPlan; j += 2) for (int i = 0; i < kPlan; i += 2) { const size_t k = p.coast.at(i, j); const float x = p.coast.x(i), y = p.coast.x(j), in = p.coast.v[k] * s.big; if (in < 90) continue; float v; if (o.deep) v = -away(p.x.v[k] - r.cx, p.y.v[k] - r.cy); else { const float e = 24, g = away(s.h.flat(x + e, y) - s.h.flat(x - e, y), s.h.flat(x, y + e) - s.h.flat(x, y - e)) / (2 * e); v = std::min(in, .42f * R) - 14 * std::max(0.f, s.h.flat(x, y)) - 60 * g + 40 * chance(i, j, s.seed + 97); if (p.table.n) { const float d = -p.table.v[k] * s.big; if (d < room) continue; v += 1.5f * std::min(0.f, d - room - 60) - 120 * p.dune.v[k]; } } if (v > best) best = v, o.x = (x - s.ox) * s.big, o.y = (y - s.oy) * s.big; }
    if (best < -1e8f) { o.r = 0; return o; } const float lean = chance(3, 1, o.seed); o.c = swing4(lean); o.q = swing(lean); return o;
}
inline float shore_of(float level, float t) { return level + (t < 0 ? -.055f * t + .0028f * t * t : -std::min(3.4f, .055f * t + .0035f * t * t)); } // how the land goes down into a lake that was dug
inline void dig(Land& l, const Pond& p) // a lake: a soft hollow with a sandy bottom, and the rectangles of its water
{
    if (p.r <= 0) return; const int i0 = down((p.x + static_cast<float>(l.half)) * .5f + .5f), j0 = down((p.y + static_cast<float>(l.half)) * .5f + .5f), far_ = down(p.r * .65f) + 135, ia = std::max(2, i0 - far_), ib = std::min(l.n - 3, i0 + far_), ja = std::max(2, j0 - far_), jb = std::min(l.n - 3, j0 + far_); const size_t w = static_cast<size_t>(l.n); const auto k = [&](int i, int j) { return static_cast<size_t>(j) * w + static_cast<size_t>(i); }; const auto in = [&](int i, int j) { return p.in(static_cast<float>(2 * i - l.half), static_cast<float>(2 * j - l.half)); };
    float low = 1e9f, bottom = 1e9f; for (int j = ja; j <= jb; ++j) for (int i = ia; i <= ib; ++i) { const float t = in(i, j), z = l.z[k(i, j)]; if (p.deep ? t > 0 : t > -22 && t < 0) low = std::min(low, z); if (t > 0) bottom = std::min(bottom, z); } Lake o; o.x = static_cast<float>(2 * i0 - l.half); o.y = static_cast<float>(2 * j0 - l.half); o.level = p.deep ? bottom + 2.4f : low - .35f; if (o.level < .9f) return;
    if (!p.deep) for (int j = ja; j <= jb; ++j) for (int i = ia; i <= ib; ++i) if (const float t = in(i, j); t > -260) { float& z = l.z[k(i, j)]; z = meet(z, shore_of(o.level, t), .5f); }
    std::vector<uint8_t> wet(l.z.size(), 0); std::vector<int> todo{j0 * l.n + i0}; if (l.z[k(i0, j0)] >= o.level) return; wet[static_cast<size_t>(todo[0])] = 1; int a = l.n, b = 0, e = l.n, f = 0; for (size_t t = 0; t < todo.size(); ++t) { const int g0 = todo[t], i = g0 % l.n, j = g0 / l.n; if (std::abs(i - i0) > far_ || std::abs(j - j0) > far_ || i < 3 || j < 3 || i > l.n - 4 || j > l.n - 4) return; a = std::min(a, i); b = std::max(b, i); e = std::min(e, j); f = std::max(f, j); for (const int g : {g0 - 1, g0 + 1, g0 - l.n, g0 + l.n}) if (!wet[static_cast<size_t>(g)] && l.z[static_cast<size_t>(g)] < o.level) wet[static_cast<size_t>(g)] = 1, todo.push_back(g); }
    const int rows_ = std::max(3, (f - e) / 40 + 1); for (int j = e - 1; j <= f + 1; j += rows_) { int g = l.n, r = 0; const int to = std::min(j + rows_, f + 2); for (int y_ = j; y_ <= to; ++y_) for (int i = a; i <= b; ++i) if (wet[k(i, y_)]) g = std::min(g, i), r = std::max(r, i); if (g > r) continue; for (int y_ = j; y_ <= to; ++y_) for (int i = g - 1; i <= r + 1; ++i) if (!wet[k(i, y_)]) l.z[k(i, y_)] = std::max(l.z[k(i, y_)], o.level + .12f); o.water.push_back({2 * (g - 1) - l.half, 2 * j - l.half, 2 * (r + 1) - l.half, 2 * to - l.half}); } // whatever the water could look out of is land a little higher than it
    o.far = static_cast<float>(std::max({b - i0, i0 - a, f - j0, j0 - e})) * 2 + 40; if (!o.water.empty()) l.lakes.push_back(o);
}
inline void tidy(std::vector<float>& z, int n, float level, float least) // puddles the sea does not reach fill up, and specks of land nobody could stand on go. least: places
{
    const size_t w = static_cast<size_t>(n); std::vector<uint8_t> seen(z.size(), 0); std::vector<int> todo; for (size_t i = 0; i < z.size(); ++i) {
        if (seen[i]) continue; const bool land = z[i] > level; todo.assign(1, static_cast<int>(i)); seen[i] = 1; bool edge = false; for (size_t k = 0; k < todo.size(); ++k) { const size_t q = static_cast<size_t>(todo[k]), x = q % w, y = q / w; if (!x || !y || x + 1 == w || y + 1 == w) { edge = true; } const auto go = [&](size_t p) { if (!seen[p] && (z[p] > level) == land) seen[p] = 1, todo.push_back(static_cast<int>(p)); }; if (x) go(q - 1); if (x + 1 < w) go(q + 1); if (y) go(q - w); if (y + 1 < w) go(q + w); }
        if (land ? static_cast<float>(todo.size()) < least : !edge) for (const int q : todo) z[static_cast<size_t>(q)] = land ? level - .6f : level + .25f; }
}
inline Land make(const Wish& wish, int threads = 4, const std::atomic<bool>* stop = nullptr) // the whole land. stop: somebody has changed their mind; what comes back then is empty
{
    Land l; const auto over_ = [&] { return stop && stop->load(); }; if (over_()) return l; const Stand s = stand(wish, wish.size == Small ? 512 : wish.size >= Huge ? 2048 : 1024); if (over_()) return l; const Recipe& r = s.r; l.w = s.w; l.half = kHalf[s.w.size]; l.n = l.half; l.rock = r.rock; l.degrees = r.degrees;
    const int n = l.n; const size_t w = static_cast<size_t>(n); l.z.resize(w * w); l.look.resize(w * w); std::vector<Spot> spots(w * w); const auto X = [&](int i) { return static_cast<float>(2 * i - l.half); }; rows(n, threads, [&](int a, int b) { for (int j = a; j < b; ++j) for (int i = 0; i < n; ++i) { const size_t k = static_cast<size_t>(j) * w + static_cast<size_t>(i); spots[k] = spot(s, X(i), X(j)); l.z[k] = spots[k].z; } }); if (over_()) return l;
    { const std::vector<float> was = l.z; rows(n, threads, [&](int a, int b) { for (int j = std::max(1, a); j < std::min(n - 1, b); ++j) for (int i = 1; i + 1 < n; ++i) { const size_t k = static_cast<size_t>(j) * w + static_cast<size_t>(i); if (was[k] < 3) continue; const float g = .25f * away(was[k + 1] - was[k - 1], was[k + w] - was[k - w]), much = ease((g - .55f) / .5f); if (much <= 0) continue; const float a_ = X(i), b_ = X(j); l.z[k] += much * (2.6f * rough(a_ / 34, b_ / 34, s.seed + 95, 3, .55f) - 1.0f * std::fabs(hills(a_ / 17, b_ / 17, s.seed + 96))); } }); } // bare rock is never smooth
    tidy(l.z, n, .3f, 120); tame(l.z, n, 2, kSteepest); if (over_()) return l;
    { const std::vector<float> was = l.z; rows(n, threads, [&](int a, int b) { for (int j = std::max(3, a); j < std::min(n - 3, b); ++j) for (int i = 3; i + 3 < n; ++i) { const float* const q = &was[static_cast<size_t>(j) * w + static_cast<size_t>(i)]; const ptrdiff_t e = n; if (q[0] <= .3f || q[3] < q[0] + 1.2f || q[-3] < q[0] + 1.2f) continue; const float low = std::min({q[3], q[-3], q[3 * e], q[-3 * e], q[2 * e + 2], q[2 * e - 2], q[2 - 2 * e], q[-2 - 2 * e]}); if (low > q[0] + 1.2f) l.z[static_cast<size_t>(j) * w + static_cast<size_t>(i)] = low - 1.2f; } }); } // no hollows in the gullies: water would have filled them with gravel
    dig(l, pond(s));
    rows(n, threads, [&](int a, int b) { for (int j = a; j < b; ++j) for (int i = 0; i < n; ++i) { const size_t k = static_cast<size_t>(j) * w + static_cast<size_t>(i); Spot o = spots[k]; Look& q = l.look[k]; if (l.z[k] < -4) continue; const float x = X(i), y = X(j); if (const Lake* const e = l.lake(x, y); e && r.bare > 0) { const float t = e->far - 40 - away(x - e->x, y - e->y); o.bare *= ease((-t + 26 * rough(x / 45, y / 45, s.seed + 99, 2) - 14) / 26); } o.z = l.z[k]; const float g = l.slope(i, j); q.shore = static_cast<uint8_t>(std::clamp(o.in, 0.f, 255.f)); q.bare = static_cast<uint8_t>(255 * part(o.bare)); q.lava = static_cast<uint8_t>(255 * part(o.lava)); if (o.z > 2) q.wood = static_cast<uint8_t>(255 * woods(s, o, x, y, g, 1)); } }); if (over_()) return l;
    // where one arrives, and what somebody would like to know about this land
    double land = 0, level = 0, coast_ = 0, sandy = 0; float best = -1e9f; for (int j = 1; j + 1 < n; ++j) for (int i = 1; i + 1 < n; ++i) { const size_t k = static_cast<size_t>(j) * w + static_cast<size_t>(i); const float z = l.z[k]; if (z <= .3f) continue; const float g = l.slope(i, j); l.top = std::max(l.top, z); ++land; l.steepest = std::max({l.steepest, std::fabs(l.z[k + 1] - z) * .5f, std::fabs(l.z[k + w] - z) * .5f}); if (z >= 2.9f && g < .0875f && !(l.lake(X(i), X(j)) && z < l.lake(X(i), X(j))->level)) ++level; for (const size_t q : {k - 1, k + 1, k - w, k + w}) if (l.z[q] <= .3f) { ++coast_; if (g < .22f) ++sandy; }
            if (i % 8 || j % 8 || z < 3.1f || z > 14 || spots[k].in < r.beach + 12) continue; float bumpy = 0; for (int b = -12; b <= 12; b += 4) for (int a = -12; a <= 12; a += 4) bumpy = std::max(bumpy, l.slope(i + a, j + b)); if (bumpy > .10f || l.look[k].wood > 60 || l.lake(X(i), X(j))) continue; const float v = -std::fabs(spots[k].in - r.beach - 55) * .8f - 160 * spots[k].cliff - 400 * bumpy - .10f * away(X(i), X(j)); if (v > best) best = v, l.ax = 2 * i - l.half, l.ay = 2 * j - l.half; }
    if (best < -1e8f) { for (int j = 8; j + 8 < n; j += 4) for (int i = 8; i + 8 < n; i += 4) { const size_t k = static_cast<size_t>(j) * w + static_cast<size_t>(i); if (l.z[k] < 2.5f || l.lake(X(i), X(j))) continue; float bumpy = 0; for (int b = -6; b <= 6; b += 2) for (int a = -6; a <= 6; a += 2) bumpy = std::max(bumpy, l.slope(i + a, j + b)); const float v = -300 * bumpy - .1f * l.z[k]; if (v > best) best = v, l.ax = 2 * i - l.half, l.ay = 2 * j - l.half; } }
    l.area = static_cast<float>(land * 4e-6); l.flat = static_cast<float>(level / std::max(1., land)); l.coast = static_cast<float>(coast_ * .00157); l.beach = static_cast<float>(sandy / std::max(1., coast_)); return l;
}
inline std::vector<Tree> grow(const Land& l, float step = 8.6f) // where trees stand: forests on the leaves, palms behind the beaches, here and there one alone on the plain
{
    std::vector<Tree> o; const uint32_t seed = lot(static_cast<int>(l.w.seed), l.w.style, 1234u); const float half = static_cast<float>(l.half); const int m = down(2 * half / step); const Recipe r = recipe(l.w); for (int j = 1; j + 1 < m; ++j) for (int i = 1; i + 1 < m; ++i) {
        const float x = (static_cast<float>(i) + .15f + .7f * chance(i, j, seed)) * step - half, y = (static_cast<float>(j) + .15f + .7f * chance(i, j, seed + 1)) * step - half, z = l.height(x, y); if (z < 1.6f) continue; if (const Lake* const e = l.lake(x, y); e && z < e->level + .3f) continue; float k[4]; l.looks(x, y, k); const int a = std::clamp(down((x + half) * .5f), 1, l.n - 2), b = std::clamp(down((y + half) * .5f), 1, l.n - 2); const float g = l.slope(a, b), luck = chance(i, j, seed + 2), size = .8f + .4f * chance(i, j, seed + 3); if (g > .78f || away(x - static_cast<float>(l.ax), y - static_cast<float>(l.ay)) < 14) continue;
        const float clump = hills(x / 75, y / 75, seed + 4) + .5f * hills(x / 28, y / 28, seed + 5); const bool sandy = k[0] > 1 && k[0] < r.beach + 30 && g < .3f && z < 9;
        if (k[2] > 128) o.push_back({x, y, 0, size}); else if (r.bare > 0) { if (k[1] < 110 && z > 1.5f && luck < .45f + .4f * clump) o.push_back({x, y, 2, size}); else if (sandy && z > 1.7f && luck < .16f * ease(clump * 1.6f)) o.push_back({x, y, 1, size}); }
        else if (sandy && l.w.style != Fjords && k[0] > r.beach - 12 && luck < .75f * ease(clump * 1.5f + .15f)) o.push_back({x, y, 1, size}); else if (!sandy && z > 3 && k[3] < 60 && luck < .012f + .30f * ease((clump - .62f) / .3f)) o.push_back({x, y, 0, size}); }
    return o;
}

// ---- the land from above, for rolling ----
struct Facts { float top = 0, area = 0, flat = 0; }; // as in Land
inline Facts preview(const Wish& wish, int wide, int high, uint8_t* bgra, int threads = 1, float round_ = 1.16f) // wide x high dots, four bytes each: blue, green, red, and how little of the deep sea it is (255 on land and in shallow water, 0 where nothing but deep sea is: there the launcher's own sea may show through). The land lies in the middle, north is up. round_: how much one sees, 1 is just the land
{
    const Stand s = stand(wish, 512); const Recipe& r = s.r; Facts f; const float half = static_cast<float>(kHalf[s.w.size]), step = 2 * round_ * kReach[s.w.size] / static_cast<float>(std::max(1, std::min(wide, high))); const size_t w = static_cast<size_t>(wide); std::vector<Spot> v(w * static_cast<size_t>(high)); const auto X = [&](int i) { return (static_cast<float>(i) + .5f - .5f * static_cast<float>(wide)) * step; }; const auto Y = [&](int j) { return (.5f * static_cast<float>(high) - static_cast<float>(j) - .5f) * step; };
    rows(high, threads, [&](int a, int b) { for (int j = a; j < b; ++j) for (int i = 0; i < wide; ++i) { const float x = X(i), y = Y(j); Spot& o = v[static_cast<size_t>(j) * w + static_cast<size_t>(i)]; if (std::max(std::fabs(x), std::fabs(y)) < half) o = spot(s, x, y); else o.z = kFloor; } });
    const Pond p = pond(s); float level_ = -1; std::vector<float> lake; if (p.r > 0) { lake.assign(v.size(), 0); float low = 1e9f, bottom = 1e9f; const auto each = [&](const auto& g) { const float far_ = p.r * 1.3f + 270; for (int j = 0; j < high; ++j) if (std::fabs(Y(j) - p.y) < far_) for (int i = 0; i < wide; ++i) if (std::fabs(X(i) - p.x) < far_) g(v[static_cast<size_t>(j) * w + static_cast<size_t>(i)], p.in(X(i), Y(j)), static_cast<size_t>(j) * w + static_cast<size_t>(i)); };
        each([&](Spot& o, float t, size_t) { if (t > -22 && t < 0) low = std::min(low, o.z); if (t > 0) bottom = std::min(bottom, o.z); }); level_ = p.deep ? bottom + 2.4f : low - .35f; if (level_ > .9f && level_ < 1e6f) each([&](Spot& o, float t, size_t k) { if (!p.deep && t > -260) o.z = std::min(o.z, shore_of(level_, t)); if (t > -40 && o.z < level_) lake[k] = level_ - o.z + .01f; if (!p.deep) o.bare *= ease((-t + 26 * rough(X(static_cast<int>(k % w)) / 45, Y(static_cast<int>(k / w)) / 45, s.seed + 99, 2) - 14) / 26); }); }
    static constexpr float kRock[6][3] = {{136, 137, 135}, {146, 126, 106}, {196, 168, 134}, {88, 88, 89}, {170, 163, 150}, {160, 157, 145}}; const auto z = [&](int i, int j) { return v[static_cast<size_t>(std::clamp(j, 0, high - 1)) * w + static_cast<size_t>(std::clamp(i, 0, wide - 1))].z; }; double land = 0, level = 0;
    for (int j = 0; j < high; ++j) for (int i = 0; i < wide; ++i) {
        const size_t at = static_cast<size_t>(j) * w + static_cast<size_t>(i); const Spot& o = v[at]; float c[3], here = 1; const float h = o.z, wet = h <= .3f ? .31f - h : lake.empty() ? 0.f : lake[at]; if (wet > 0) { const float t = part(wet / 30), a = std::sqrt(t); static constexpr float deep[3] = {17, 64, 122}, mid[3] = {36, 168, 190}, pale[3] = {150, 232, 216}; for (int e = 0; e < 3; ++e) c[e] = mix(mix(pale[e], mid[e], ease(wet / 5)), deep[e], ease(a * 1.08f)); if (h <= .3f) here = 1 - ease((a * 1.08f - .45f) / .55f); }
        else {
            const float gx = (z(i + 1, j) - z(i - 1, j)) / (2 * step), gy = (z(i, j - 1) - z(i, j + 1)) / (2 * step), g = away(gx, gy), x = X(i), y = Y(j); ++land; f.top = std::max(f.top, h); if (h >= 2.9f && g < .0875f) ++level; const float wood = woods(s, o, x, y, g, 1), n = chance(i, j, 5u) - .5f; static constexpr float sand[3] = {246, 222, 166}, low[3] = {132, 180, 86}, hill[3] = {112, 150, 76}, trees[3] = {54, 102, 52}, lava[3] = {74, 70, 70};
            const bool by_lake = !lake.empty() && level_ > 0 && h < level_ + .9f && p.in(x, y) > -26; const float dry = by_lake ? ease((h - level_ - .35f) / .4f) : ease((h - 1.95f) / .9f) * (1 - .97f * o.bare), up = part(h / 220), rocky = ease((g - (r.degrees == 34 ? .62f : .74f)) / .16f); for (int e = 0; e < 3; ++e) { float t = mix(low[e], hill[e], up); t = mix(t, trees[e] * (1 + .30f * n), wood); t = mix(sand[e], t, dry); t = mix(t, lava[e], o.lava * .9f); c[e] = mix(t, kRock[r.rock][e], rocky); }
            const float lift = 1.3f, light = (.50f * lift * gx - .50f * lift * gy + .71f) / std::sqrt(1 + lift * lift * g * g) / .71f, around = part((h - .25f * (z(i - 6, j) + z(i + 6, j) + z(i, j - 6) + z(i, j + 6))) / (6 * step) * .9f + .5f), k = std::clamp(light, .46f, 1.36f) * mix(.80f, 1.14f, around); for (float& t : c) t *= k; }
        uint8_t* const q = bgra + 4 * at; for (int e = 0; e < 3; ++e) q[2 - e] = static_cast<uint8_t>(std::clamp(c[e], 0.f, 255.f)); q[3] = static_cast<uint8_t>(255 * here + .5f); }
    f.area = static_cast<float>(land * step * step * 1e-6); f.flat = static_cast<float>(level / std::max(1., land)); if (s.w.size != Small) { // the finest rain is left out here. It makes the tops a little higher and the plains a little smaller, always by about the same (measured with test.cpp, look)
        static constexpr float up_[Styles] = {1.045f, 1.038f, 1.002f, 1.035f, 1.035f, 1.143f, 1.007f, 1.026f}, less[Styles] = {.049f, .028f, -.002f, .033f, .040f, .115f, .004f, .060f}; f.top *= up_[s.w.style]; f.flat = std::max(0.f, f.flat - less[s.w.style]); }
    return f;
}
} // namespace land_maker
#if defined(_MSC_VER)
#pragma float_control(pop) // the word about sums and products goes on to the end of the file it is included in: it only makes them exact
#endif
