// mountain.hpp: the shapes of the Mountain tool. One call gives how much higher a mountain makes the land at a place; it is added onto the land that is there, and runs out to nothing at its foot.
//   mountain::Look m{mountain::Peak, seed, 300, 1200};  const float up = mountain::at(m, x - middle_x, y - middle_y);
// Another seed is another mountain of the same kind. How it gets its valleys: the land rises slowly while rain runs down over it, and every stream digs as deep as the land above it gives it water
// (the stream power law, solved from the sea upwards, so big steps in time are fine: Braun and Willett 2013). First roughly, then finer and finer. That happens once for each mountain, see ready(); after that a place costs a few nanoseconds.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <vector>

namespace mountain
{
enum Kind { Peak, Ridge, Massif, Volcano, Kinds };
struct Look { int kind = Peak; uint32_t seed = 1; float high = 300, wide = 1200, turn = 0; }; // high: metres from its foot to its top. wide: metres from one side of its foot to the other, where it is widest. turn: how far it is turned, in radians

// ---- chance ----
inline uint32_t stir(uint32_t h) { h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return h ^ h >> 15; }
inline float chance(int i, int j, uint32_t s) { return static_cast<float>(stir(static_cast<uint32_t>(i) * 374761393u + static_cast<uint32_t>(j) * 668265263u + s * 2246822519u + 77u) >> 8) / 16777216.f; } // 0 to 1
inline float ease(float t) { t = std::clamp(t, 0.f, 1.f); return t * t * t * (t * (t * 6 - 15) + 10); }
inline float bumps(float x, float y, uint32_t s) // soft hills and hollows, one about every metre, -1 to 1
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b);
    const auto at_ = [&](int p, int q) { const float t = chance(i + p, j + q, s) * 6.2831853f; return std::cos(t) * (u - static_cast<float>(p)) + std::sin(t) * (v - static_cast<float>(q)); }; const float p = ease(u), q = ease(v);
    return 1.42f * ((at_(0, 0) * (1 - p) + at_(1, 0) * p) * (1 - q) + (at_(0, 1) * (1 - p) + at_(1, 1) * p) * q);
}
inline float rough(float x, float y, uint32_t s, int many, float less = .5f) { float o = 0, a = 1, all = 0; for (int k = 0; k < many; ++k) { o += a * bumps(x, y, s + static_cast<uint32_t>(k) * 101u); all += a; a *= less; x = x * 2.03f + 17.3f; y = y * 2.03f - 9.1f; } return o / all; }

// ---- rain ----
struct Rain // a square of n x n places, from -kSide to kSide both ways; heights and lengths in the same measure: 1 is about half the mountain's width
{
    int n = 0; float d = 0; std::vector<float> h, up, hard; std::vector<uint8_t> land; // up: how quickly the land rises there. hard: how well the rock stands. land: 0 = outside of the mountain, the water leaves there
    void smooth(int times) // small unevenness goes: what the rain draws from place to place is only the squared paper
    {
        const size_t w = static_cast<size_t>(n); for (int t = 0; t < times; ++t) { soft = h; for (size_t y = 1; y + 1 < w; ++y) for (size_t x = 1; x + 1 < w; ++x) if (const size_t i = y * w + x; land[i]) h[i] = soft[i] * .25f + (soft[i - 1] + soft[i + 1] + soft[i - w] + soft[i + w]) * .125f + (soft[i - w - 1] + soft[i - w + 1] + soft[i + w - 1] + soft[i + w + 1]) * .0625f; }
    }
    void crests(float how) // smooth() rounds the crests too: they get their edge back, the valleys stay round
    {
        const std::vector<float> as = h; smooth(2); for (size_t i = 0; i < h.size(); ++i) h[i] = land[i] ? as[i] + how * std::max(0.f, as[i] - h[i]) : 0;
    }
    float top() const { float t = 1e-6f; for (const float z : h) t = std::max(t, z); return t; }
    std::vector<int> to, first, from, order, spare; std::vector<float> far_, water, soft;
    void size(int m, float side) { n = m; d = 2 * side / static_cast<float>(m - 1); const size_t k = static_cast<size_t>(m) * static_cast<size_t>(m); h.assign(k, 0); up.assign(k, 0); hard.assign(k, 1); land.assign(k, 0); }
    // digs: how quickly water digs; time: of one step; steep: a slope steeper than this slides down; creep: how much soft ground levels itself out in one step (0 to 1), low down and high up; by: how much the ways down differ in length
    void run(int times, float digs, float time, float steep, float creep, float creep_high, float by, uint32_t seed)
    {
        const int m = n; const size_t w = static_cast<size_t>(m), all = w * w; to.assign(all, -1); far_.resize(all); water.resize(all); order.resize(all); from.resize(all); first.resize(all + 1);
        const int go[8] = {1, -1, m, -m, m + 1, m - 1, -m + 1, -m - 1}; constexpr int kT = 61; std::vector<std::array<float, 8>> odd(static_cast<size_t>(kT * kT)); // every way down is a little longer or shorter than on squared paper: else all valleys would run along its lines
        for (int i = 0; i < kT * kT; ++i) for (int e = 0; e < 8; ++e) odd[static_cast<size_t>(i)][static_cast<size_t>(e)] = 1 / ((e < 4 ? 1.f : 1.41421356f) * d * (1 + by * (2 * chance(i, e, seed) - 1)));
        std::vector<int> mine; mine.reserve(all); for (size_t i = 0; i < all; ++i) if (land[i]) mine.push_back(static_cast<int>(i));
        for (int t = 0; t < times; ++t) {
            float top = 1e-6f; std::fill(first.begin(), first.end(), 0);
            for (const int i : mine) { const size_t k = static_cast<size_t>(i); const std::array<float, 8>& o = odd[static_cast<size_t>(i / m % kT * kT + i % m % kT)]; const float z = h[k]; top = std::max(top, z); float best = 0; int q = i; float f = 1; for (size_t e = 0; e < 8; ++e) { const float s = (z - h[static_cast<size_t>(i + go[e])]) * o[e]; if (s > best) { best = s; q = i + go[e]; f = o[e]; } } to[k] = q; far_[k] = f; if (q != i) ++first[static_cast<size_t>(q) + 1]; }
            for (size_t i = 0; i < all; ++i) first[i + 1] += first[i]; spare.assign(first.begin(), first.end() - 1); for (const int i : mine) if (const int q = to[static_cast<size_t>(i)]; q != i) from[static_cast<size_t>(spare[static_cast<size_t>(q)]++)] = i; // who flows into whom
            size_t end_ = 0; spare.clear(); const auto follow = [&](int start) { spare.push_back(start); while (!spare.empty()) { const int i = spare.back(); spare.pop_back(); order[end_++] = i; for (int e = first[static_cast<size_t>(i)]; e < first[static_cast<size_t>(i) + 1]; ++e) spare.push_back(from[static_cast<size_t>(e)]); } }; // from the foot upwards, stream by stream
            for (size_t i = 0; i < all; ++i) if (!land[i]) { if (first[i + 1] > first[i]) follow(static_cast<int>(i)); } else if (to[i] == static_cast<int>(i)) follow(static_cast<int>(i));
            for (size_t q = 0; q < end_; ++q) water[static_cast<size_t>(order[q])] = d * d; for (size_t q = end_; q-- > 0;) { const size_t i = static_cast<size_t>(order[q]); if (const int r = to[i]; r >= 0 && r != static_cast<int>(i)) water[static_cast<size_t>(r)] += water[i]; }
            for (size_t q = 0; q < end_; ++q) { const size_t i = static_cast<size_t>(order[q]); if (!land[i]) continue; const size_t r = static_cast<size_t>(to[i]); if (r == i) { h[i] += time * up[i]; continue; } const float f = digs * time * std::sqrt(water[i]) * far_[i] / hard[i]; h[i] = std::min((h[i] + time * up[i] + f * h[r]) / (1 + f), h[r] + steep * hard[i] / far_[i]); }
            if (creep > 0 || creep_high > 0) { soft = h; for (const int i : mine) { const size_t q = static_cast<size_t>(i); const float low = 1 - std::min(1.f, soft[q] / top * 1.25f); h[q] = soft[q] + (creep_high + (creep - creep_high) * low * low) * ((soft[q - 1] + soft[q + 1] + soft[q - w] + soft[q + w]) / 4 - soft[q]); } }
        }
    }
};
inline float between(const std::vector<float>& h, int n, float x, float y) // the height between the places of a square of numbers, softly round: x and y count places
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b); if (i < 1 || j < 1 || i + 2 >= n || j + 2 >= n) return 0; const float* const p = &h[static_cast<size_t>(j - 1) * static_cast<size_t>(n) + static_cast<size_t>(i - 1)];
    const auto four = [](float a_, float b_, float c, float e, float t) { return b_ + .5f * t * (c - a_ + t * (2 * a_ - 5 * b_ + 4 * c - e + t * (3 * (b_ - c) + e - a_))); }; const size_t w = static_cast<size_t>(n);
    return four(four(p[0], p[1], p[2], p[3], u), four(p[w], p[w + 1], p[w + 2], p[w + 3], u), four(p[2 * w], p[2 * w + 1], p[2 * w + 2], p[2 * w + 3], u), four(p[3 * w], p[3 * w + 1], p[3 * w + 2], p[3 * w + 3], u), v);
}

// ---- the four kinds ----
constexpr float kCrag = .007f; // how far the rock of steep places stands out, of the height
constexpr float kSide = 1.08f; constexpr int kFine = 1024, kLevels = 6; // the square a shape is kept in reaches a little past its foot; kFine x kFine places, and coarser copies of it for small mountains
struct Shape { int kind = -1; uint32_t seed = 0; std::array<std::vector<float>, kLevels> h; std::array<float, kLevels> most{}; float x = 0, y = 0, half = 1, tell[8]{}; }; // h: 0 to 1, most: the highest in each of them. x, y: the middle of what is there, half: how far it reaches from it
struct Plan // what a mountain is made of
{
    int kind; uint32_t seed; std::array<std::array<float, 4>, 8> tops{}; int many = 0; float a = 0, b = 0;
    Plan(int k, uint32_t s) : kind(k), seed(stir(s * 7919u + static_cast<uint32_t>(k) * 104729u + 13u))
    {
        const auto r = [&](int i) { return chance(i, 3, seed); }; a = r(0); b = r(1); const auto set = [&](int i, float p, float q, float u, float v) { tops[static_cast<size_t>(i)] = {p, q, u, v}; };
        if (kind == Peak) { many = 3 + static_cast<int>(r(2) * 2.99f); float turn_ = r(3) * 6.2831853f; for (int i = 0; i < many; ++i) { set(i, turn_, .55f + .45f * r(10 + i), .55f + .45f * r(20 + i), r(30 + i)); turn_ += 6.2831853f / static_cast<float>(many) * (.7f + .6f * r(40 + i)); } } // its ridges: the way they run, how strong, how long, how they bend
        if (kind == Massif) { many = 5 + static_cast<int>(r(2) * 2.99f); const float turn_ = r(3) * 6.2831853f; for (int i = 0; i < many; ++i) { const float w = turn_ + (static_cast<float>(i) + .7f * r(10 + i)) * 2.399963f, q = i ? .22f + .26f * r(20 + i) : .08f; set(i, std::cos(w) * q, std::sin(w) * q * .85f, i ? .50f + .50f * r(30 + i) : .95f, .09f + .07f * r(40 + i)); } } // its tops: where, how high, how broad
        if (kind == Volcano) { many = 1 + static_cast<int>(r(2) * 2.99f); for (int i = 0; i < many; ++i) { const float w = r(10 + i) * 6.2831853f, q = .45f + .20f * r(20 + i); set(i, std::cos(w) * q, std::sin(w) * q, .055f + .035f * r(30 + i), .085f + .04f * r(40 + i)); } } // its small side cones: where, how high, how broad
    }
    float crest(float x) const { return .12f * std::sin(x * 2.4f + a * 6.28f) + .11f * bumps(x * 1.9f + 7, a * 50, seed + 5); } // where the line of a long ridge runs
    float edge(float x, float y) const // 1 in the middle, 0 at the foot, less outside
    {
        if (kind == Ridge) { const float c = crest(x), w = (.84f + .17f * rough(x * 2.2f, y > c ? 9.f : -9.f, seed + 6, 3)) * std::sqrt(std::max(0.f, 1 - std::pow(std::fabs(x) / .98f, 2.f))); return w > .02f ? 1 - std::fabs(y - c) / w : -1; }
        const float m = kind == Volcano ? .90f : kind == Massif ? .84f : .80f, by = kind == Volcano ? .10f : .24f, r = std::max(1e-5f, std::hypot(x, y)); return 1 - r / std::clamp(m + by * rough(x / r * 1.25f + 40, y / r * 1.25f - 40, seed + 1, 3, .55f), .5f, .99f);
    }
    std::array<float, 2> made(float x, float y, float e) const // how quickly the land comes up there, and how well its rock stands
    {
        const float wx = x + .08f * rough(x * 2.6f, y * 2.6f, seed + 11, 3), wy = y + .08f * rough(x * 2.6f + 31, y * 2.6f - 7, seed + 12, 3), foot = ease(e / .55f); e = std::max(0.f, e);
        if (kind == Peak) { const float r = std::hypot(wx, wy), w = std::atan2(wy, wx); float arm = 0; for (int i = 0; i < many; ++i) { const auto& t = tops[static_cast<size_t>(i)]; const float q = std::fabs(std::remainder(w - t[0] - (t[3] - .5f) * 1.8f * r, 6.2831853f)) * r / .075f; arm = std::max(arm, t[1] * std::exp(-q * q) * ease((t[2] * .95f - r) / .45f)); } const float core = std::exp(-(r / .21f) * (r / .21f)), tip = std::exp(-(r / .065f) * (r / .065f)); return {.012f + .080f * foot + .46f * core + .15f * tip + .36f * arm + .25f * std::exp(-(r / .44f) * (r / .44f)), .64f + .60f * core + .25f * tip + .30f * arm + .25f * std::exp(-(r / .42f) * (r / .42f))}; }
        if (kind == Ridge) return {.03f * foot, .85f + .50f * rough(x * 3.1f, y * 3.1f, seed + 13, 2) + .35f * e};
        if (kind == Massif) return {.03f * foot, .80f + .55f * rough(x * 3.1f, y * 3.1f, seed + 13, 2) + .25f * e};
        return {0, .75f + .55f * e + .55f * rough(x * 2.3f, y * 2.3f, seed + 13, 2)};
    }
    float cone(float x, float y) const // before the rain. A volcano: gentle at its foot, steeper and steeper to the top. A ridge: a long roof with tops and saddles. An old massif: a high, wavy block with several tops
    {
        const float e = std::clamp(edge(x, y), 0.f, 1.f); if (kind == Volcano) return std::pow(e, 2.3f);
        const float wx = x + .07f * rough(x * 2.6f, y * 2.6f, seed + 11, 3), wy = y + .07f * rough(x * 2.6f + 31, y * 2.6f - 7, seed + 12, 3); if (kind == Ridge) { const float line_ = ease((.99f - std::fabs(wx)) / .75f) * (.74f + .62f * rough(wx * 2.6f, b * 40, seed + 7, 2)); return std::pow(std::max(0.f, e + .10f * rough(x * 5, y * 5, seed + 14, 3) * e), 1.60f) * std::max(.10f, line_); }
        float o = 0; for (int i = 0; i < many; ++i) { const auto& t = tops[static_cast<size_t>(i)]; const float q = std::hypot(wx - t[0], wy - t[1]) / (t[3] * 1.25f); o = std::max(o, t[2] * std::exp(-q * q / 2)); } return ease(e / .60f) * (.52f + .12f * rough(x * 4.2f, y * 4.2f, seed + 14, 3) + .46f * o);
    }
};
struct Grounds { int n = 0; float d = 0; std::vector<float> edge, up, hard, x, y, bx, by; }; // the plan on a square of its own, coarse: it is soft, so the finer squares read it from here. x, y: which place of the plan lies here; bx, by: how far it was bent the last time
inline float straight(const std::vector<float>& h, int n, float x, float y) { x = std::clamp(x, 0.f, static_cast<float>(n) - 1.001f); y = std::clamp(y, 0.f, static_cast<float>(n) - 1.001f); const int i = static_cast<int>(x), j = static_cast<int>(y); const float u = x - static_cast<float>(i), v = y - static_cast<float>(j); const float* const p = &h[static_cast<size_t>(j) * static_cast<size_t>(n) + static_cast<size_t>(i)]; return (p[0] * (1 - u) + p[1] * u) * (1 - v) + (p[n] * (1 - u) + p[n + 1] * u) * v; }
inline Grounds grounds(const Plan& p)
{
    Grounds g; g.n = 192; g.d = 2 * kSide / static_cast<float>(g.n - 1); const size_t k = static_cast<size_t>(g.n) * static_cast<size_t>(g.n); for (std::vector<float>* v : {&g.edge, &g.up, &g.hard, &g.x, &g.y, &g.bx, &g.by}) v->assign(k, 0);
    for (int y = 0; y < g.n; ++y) for (int x = 0; x < g.n; ++x) { const float u = static_cast<float>(x) * g.d - kSide, v = static_cast<float>(y) * g.d - kSide; const size_t i = static_cast<size_t>(y * g.n + x); g.x[i] = u; g.y[i] = v; const float e = g.edge[i] = p.edge(u, v); if (e < -.25f) { g.up[i] = 0; g.hard[i] = .6f; continue; } const auto [a, b] = p.made(u, v, e); g.up[i] = a; g.hard[i] = b * (1 + .28f * rough(u * 7, v * 7, p.seed + 21, 2)); }
    return g;
}
inline Grounds bent(const Grounds& g, float far_, float wide, uint32_t seed) // everything is pushed to the side a little, here so and there so: water on squared paper likes to run straight along its lines
{
    Grounds o = g; for (int y = 0; y < g.n; ++y) for (int x = 0; x < g.n; ++x) { const float u = static_cast<float>(x) * g.d - kSide, v = static_cast<float>(y) * g.d - kSide, by = far_ * ease((1.02f - std::max(std::fabs(u), std::fabs(v))) / .3f); const size_t i = static_cast<size_t>(y * g.n + x); o.bx[i] = by * bumps(u / wide, v / wide, seed); o.by[i] = by * bumps(u / wide + 71, v / wide - 23, seed + 1);
        const float X = static_cast<float>(x) + o.bx[i] / g.d, Y = static_cast<float>(y) + o.by[i] / g.d; o.edge[i] = straight(g.edge, g.n, X, Y); o.up[i] = straight(g.up, g.n, X, Y); o.hard[i] = straight(g.hard, g.n, X, Y); o.x[i] = straight(g.x, g.n, X, Y); o.y[i] = straight(g.y, g.n, X, Y); }
    return o;
}
inline void finer(Rain& r, int m, const Plan& p, const Grounds& g, float noise) // the same land with more places. The first time: as it stands before the rain
{
    const Rain was = std::move(r); r = {}; r.size(m, kSide); const float to_g = r.d / g.d, to_was = was.n ? r.d / was.d : 0, per = was.n ? 1 / was.d : 0, top = was.n ? was.top() : 1;
    for (int y = 3; y + 3 < m; ++y) for (int x = 3; x + 3 < m; ++x) { const float gx = static_cast<float>(x) * to_g, gy = static_cast<float>(y) * to_g; if (straight(g.edge, g.n, gx, gy) <= 0) continue; const size_t i = static_cast<size_t>(y * m + x); r.land[i] = 1; r.up[i] = straight(g.up, g.n, gx, gy); r.hard[i] = straight(g.hard, g.n, gx, gy);
        float z = was.n ? std::max(0.f, between(was.h, was.n, static_cast<float>(x) * to_was + straight(g.bx, g.n, gx, gy) * per, static_cast<float>(y) * to_was + straight(g.by, g.n, gx, gy) * per)) : p.kind != Peak ? p.cone(static_cast<float>(x) * r.d - kSide, static_cast<float>(y) * r.d - kSide) : 0; z += noise * top * chance(x, y, p.seed + 31); r.h[i] = std::max(1e-6f, z); }
}
inline std::shared_ptr<const Shape> make(int kind, uint32_t seed)
{
    auto s = std::make_shared<Shape>(); s->kind = kind; s->seed = seed; const Plan p(kind, seed); Grounds g = grounds(p); Rain r;
    struct Way { float digs, steep, low, high; }; const Way way = kind == Peak ? Way{1, 1.45f, .55f, .05f} : kind == Ridge ? Way{.60f, 1.30f, .34f, .16f} : kind == Massif ? Way{.62f, 1.75f, .36f, .22f} : Way{.30f, 2.3f, .16f, .08f}; const bool grows = kind == Peak; const auto bend = [&](float far_, float wide, uint32_t k) { g = bent(g, far_, wide, p.seed + k); }; float steep = way.steep;
    // the peak comes up while it rains, until as much is washed away as rises: first free, to see how high it gets, then no slope stays steeper than its rock can stand. The other three stand there already, and the rain cuts into them for a while: long enough for valleys, too short to wear it all down
    finer(r, 128, p, g, grows ? .02f : .010f); if (grows) { r.run(24, 1, .7f, 1e6f, 0, 0, .28f, p.seed); steep *= r.top(); r.run(26, 1, .5f, steep, .02f, 0, .28f, p.seed); } else r.run(10, way.digs, .12f, steep, way.low * .06f, way.high * .04f, .28f, p.seed);
    bend(.050f, .42f, 51); finer(r, 256, p, g, .004f); r.run(grows ? 16 : 8, way.digs, grows ? .4f : .06f, steep, way.low * .30f, way.high * .20f, .26f, p.seed + 1);
    bend(.014f, .13f, 53); finer(r, 512, p, g, .0015f); r.run(grows ? 6 : 4, way.digs, grows ? .25f : .04f, steep, way.low * .75f, way.high * .60f, .24f, p.seed + 2); r.run(2, way.digs, grows ? .15f : .02f, steep, way.low * .75f, way.high * .60f, .12f, p.seed + 3); r.smooth(2); r.crests(2.2f);
    bend(.006f, .055f, 55); finer(r, kFine, p, g, 0); s->tell[1] = steep; // finer than that no rain falls: it would draw the lines of the squared paper into every slope
    const int n = r.n;
    if (kind == Volcano) { // its crater, and its small side cones
        const float wide = .125f + .03f * p.b; float rim = 0; for (int q = 0; q < 64; ++q) { const float a = static_cast<float>(q) * .0981748f; rim += p.cone(std::cos(a) * wide, std::sin(a) * wide) / 64; } const auto place_ = [&](float v) { return std::clamp(static_cast<int>((v + kSide) / r.d), 0, n - 1); };
        const auto each = [&](float cx, float cy, float reach_, auto what) { for (int y = place_(cy - reach_); y <= place_(cy + reach_); ++y) for (int x = place_(cx - reach_); x <= place_(cx + reach_); ++x) if (float& z = r.h[static_cast<size_t>(y * n + x)]; z > 0) { const float gx = static_cast<float>(x) * r.d / g.d, gy = static_cast<float>(y) * r.d / g.d; what(straight(g.x, g.n, gx, gy), straight(g.y, g.n, gx, gy), z); } };
        for (int i = 0; i < p.many; ++i) { const auto& c = p.tops[static_cast<size_t>(i)]; float worn = .6f, near_ = 9; each(c[0], c[1], .08f, [&](float u, float v, float z) { if (const float q = std::hypot(u - c[0], v - c[1]); q < near_) near_ = q, worn = std::clamp(z / std::max(.01f, p.cone(u, v)), .6f, 1.f); }); /* so much the rain has left of the big one's flank there */
            each(c[0], c[1], c[3] * 1.2f + .08f, [&](float u, float v, float& z) { const float q = std::hypot(u - c[0], v - c[1]) * (1 + .12f * bumps(u * 14, v * 14, p.seed + 41)) / c[3], in = 1 - q; if (in > 0) z = std::max(z, z + ease(in / .22f) * (p.cone(u, v) * worn - z + c[2] * std::min(1.5f * in * (in < .3f ? .5f + in / .6f : 1.f), .62f + 1.2f * std::max(0.f, q - .28f)))); }); }
        each(0, 0, .30f, [&](float u, float v, float& z) { const float q = std::max(.004f, std::hypot(u, v)), low = .13f * ease((std::cos(std::atan2(v, u) - p.a * 6.2831853f) - .45f) / .5f), rc = wide * (1 + .20f * rough(u / q * 1.6f, v / q * 1.6f, p.seed + 42, 2)); z = std::min(z, std::max(rim - low + (q - rc) * 2.7f + .010f * rough(u * 40, v * 40, p.seed + 44, 2), rim - .19f + .016f * rough(u * 16, v * 16, p.seed + 43, 2))); }); }
    if (kind == Peak) { // one point is the highest, not a whole crest: a blunt top gets a tip, a needle loses a little of its own
        size_t best = 0; for (size_t i = 0; i < r.h.size(); ++i) if (r.h[i] > r.h[best]) best = i; const float cx = static_cast<float>(best % static_cast<size_t>(n)), cy = static_cast<float>(best / static_cast<size_t>(n)); float round_ = 0; for (int q = 0; q < 32; ++q) { const float w = static_cast<float>(q) * .19634954f; round_ += between(r.h, n, cx + std::cos(w) * .025f / r.d, cy + std::sin(w) * .025f / r.d) / 32; } const float tip = -.06f + .21f * ease((round_ / r.h[best] - .855f) / .045f); s->tell[2] = round_ / r.h[best];
        for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) if (const float in = 1 - std::hypot(static_cast<float>(x) - cx, static_cast<float>(y) - cy) * r.d / .24f; in > 0) r.h[static_cast<size_t>(y * n + x)] *= 1 + tip * std::pow(in, 1.15f); }
    float top = r.top(); { r.soft = r.h; const float per = .8f / (2 * r.d * top); for (int y = 1; y + 1 < n; ++y) for (int x = 1; x + 1 < n; ++x) { const size_t i = static_cast<size_t>(y * n + x), w_ = static_cast<size_t>(n); if (!r.land[i] || r.soft[i] < .02f * top) continue; const float gx = (r.soft[i + 1] - r.soft[i - 1]) * per, gy = (r.soft[i + w_] - r.soft[i - w_]) * per, sheer = ease((std::sqrt(gx * gx + gy * gy) - 1.3f) / 1.4f); if (sheer <= 0) continue;
        const float u = static_cast<float>(x) * r.d, v = static_cast<float>(y) * r.d; r.h[i] += sheer * top * kCrag * (.5f - 1.4f * std::fabs(bumps(u * 29, v * 29, p.seed + 61)) + .45f * bumps(u * 71, v * 71, p.seed + 62)); } } // where it is steep the rock stands out in ribs and steps
    top = r.top(); float x0 = 9, y0 = 9, x1 = -9, y1 = -9; constexpr float toe = .03f; s->tell[0] = top;
    for (int y = 0; y < n; ++y) for (int x = 0; x < n; ++x) { float& z = r.h[static_cast<size_t>(y * n + x)]; if (z <= 0) continue; z /= top; z = z * z / (z + toe) * (1 + toe); if (z > .01f) { const float u = static_cast<float>(x) * r.d - kSide, v = static_cast<float>(y) * r.d - kSide; x0 = std::min(x0, u); x1 = std::max(x1, u); y0 = std::min(y0, v); y1 = std::max(y1, v); } } // it runs out softly at its foot
    s->x = (x0 + x1) / 2; s->y = (y0 + y1) / 2; s->half = std::max(x1 - x0, y1 - y0) / 2; s->h[0] = std::move(r.h);
    for (size_t l = 1; l < kLevels; ++l) { const int m = n >> l, w = n >> (l - 1); const std::vector<float>& a = s->h[l - 1]; std::vector<float>& b = s->h[l]; b.resize(static_cast<size_t>(m) * static_cast<size_t>(m)); for (int y = 0; y < m; ++y) for (int x = 0; x < m; ++x) { const size_t i = static_cast<size_t>(2 * y * w + 2 * x), e = static_cast<size_t>(w); b[static_cast<size_t>(y * m + x)] = (a[i] + a[i + 1] + a[i + e] + a[i + e + 1]) / 4; } }
    for (size_t l = 0; l < kLevels; ++l) for (const float z : s->h[l]) s->most[l] = std::max(s->most[l], z);
    return s;
}
inline std::shared_ptr<const Shape> ready(int kind, uint32_t seed) // the shape of a mountain: the last eight are kept. May be asked from any thread, also ahead of time
{
    static std::mutex door; static std::vector<std::shared_ptr<const Shape>> kept; { const std::lock_guard<std::mutex> in(door); for (size_t i = 0; i < kept.size(); ++i) if (kept[i]->kind == kind && kept[i]->seed == seed) { const auto s = kept[i]; kept.erase(kept.begin() + static_cast<ptrdiff_t>(i)); kept.push_back(s); return s; } }
    const auto s = make(std::clamp(kind, 0, Kinds - 1), seed); const std::lock_guard<std::mutex> in(door); kept.push_back(s); if (kept.size() > 8) kept.erase(kept.begin()); return s;
}
struct Placed // a mountain ready to be asked for many places
{
    std::shared_ptr<const Shape> s; Look look; const std::vector<float>* h = nullptr; int n = 0; float c = 1, e = 0, k = 1, x = 0, y = 0, up = 1, full = 1;
    Placed() = default; explicit Placed(const Look& l) : s(ready(l.kind, l.seed)), look(l)
    {
        if (l.kind == Peak || l.kind == Volcano) full = std::clamp(1 - .75f * (l.high / std::max(1.f, l.wide / 2) - .5f), .66f, 1.f); // very high for its width: then its body gets broader, or its top would be a needle
        const float per = s->half / std::max(1.f, l.wide / 2) * (1 + (l.kind == Peak ? .33f : .56f) * (1 - full)), cell = 2 * kSide / static_cast<float>(kFine - 1) / per; size_t v = 0; while (v + 1 < kLevels && cell * static_cast<float>(1 << v) < .9f) ++v; h = &s->h[v]; n = kFine >> v; up = l.high / std::max(.1f, s->most[v]); // a small mountain is read from a coarser copy: finer than a metre nothing can be kept
        const float d = 2 * kSide / static_cast<float>(kFine - 1) * static_cast<float>(1 << v); k = per / d; c = std::cos(l.turn) * k; e = std::sin(l.turn) * k; const float in = (static_cast<float>(1 << v) - 1) / 2 / static_cast<float>(1 << v); x = (s->x + kSide) / d - in; y = (s->y + kSide) / d - in;
    }
    float operator()(float dx, float dy) const { const float z = std::max(0.f, between(*h, n, x + dx * c + dy * e, y - dx * e + dy * c)); return full < 1 && z > 0 ? look.high * std::pow(z * up / look.high, full) : up * z; }
};
inline float reach(const Look& l) { return l.wide * .78f; } // farther from its middle than this it is nothing: the square one has to go over
inline float at(const Look& l, float dx, float dy) // how much higher the land gets there, in metres. dx, dy: from its middle
{
    thread_local Placed p; if (!p.s || p.look.kind != l.kind || p.look.seed != l.seed || p.look.wide != l.wide || p.look.turn != l.turn || p.look.high != l.high) p = Placed(l); return p(dx, dy);
}
} // namespace mountain
