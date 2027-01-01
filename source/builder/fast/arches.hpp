// arches.hpp: natural arches of rock, grown out of numbers: thick soft lines, an opening cut out of them, then what wind and water do to rock (hollows, flutes, beds, broken blocks). The road runs along y, z 0 is the road, x < 0 is the
// side of the mountain. Out comes a net of triangles with the paint of the mountains' rock laid over it, and a coarser one for feet and tires.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <map>
#include <numeric>
#include <thread>
#include <vector>
#include "rock.hpp"
namespace arches {
using namespace std;
struct F3 { float x = 0, y = 0, z = 0; float& operator[](int i) { return (&x)[i]; } float operator[](int i) const { return (&x)[i]; } };
static F3 operator+(F3 a, F3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; } static F3 operator-(F3 a, F3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; } static F3 operator*(F3 a, float s) { return {a.x * s, a.y * s, a.z * s}; } static F3 mul(F3 a, F3 b) { return {a.x * b.x, a.y * b.y, a.z * b.z}; }
static float dot(F3 a, F3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; } static F3 cross(F3 a, F3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; } static float len(F3 a) { return sqrtf(dot(a, a)); } static F3 unit(F3 a) { return a * (1 / max(1e-9f, len(a))); }
static float sat(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; } static float mixf(float a, float b, float t) { return a + (b - a) * t; } static float ease(float a, float b, float v) { v = sat((v - a) / (b - a)); return v * v * (3 - 2 * v); }
static uint32_t lot(int i, int j, int k, uint32_t s) { uint32_t h = uint32_t(i) * 374761393u + uint32_t(j) * 668265263u + uint32_t(k) * 1274126177u + s * 2246822519u + 77u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return h ^ h >> 15; }
static float part(uint32_t h) { return float(h >> 8) / 16777216.f; }
static float noise(F3 p, uint32_t s) // -1 .. 1, soft hills in space
{
    const int i = int(floorf(p.x)), j = int(floorf(p.y)), k = int(floorf(p.z)); const float a = p.x - i, b = p.y - j, c = p.z - k; const auto f = [](float t) { return t * t * t * (t * (t * 6 - 15) + 10); }; const float u = f(a), v = f(b), w = f(c); float q[8];
    for (int n = 0; n < 8; ++n) { const int di = n & 1, dj = n >> 1 & 1, dk = n >> 2; const uint32_t h = lot(i + di, j + dj, k + dk, s); const float x = a - di, y = b - dj, z = c - dk; const float g = h & 1 ? x : -x, e = h & 2 ? y : -y, d = h & 4 ? z : -z; switch ((h >> 3) % 6) { case 0: q[n] = g + e; break; case 1: q[n] = g + d; break; case 2: q[n] = e + d; break; case 3: q[n] = g - e; break; case 4: q[n] = d - g; break; default: q[n] = e - d; } }
    return mixf(mixf(mixf(q[0], q[1], u), mixf(q[2], q[3], u), v), mixf(mixf(q[4], q[5], u), mixf(q[6], q[7], u), v), w);
}
static float many(F3 p, int n, uint32_t s) { float o = 0, k = 1, all = 0; for (int t = 0; t < n; ++t) { o += k * noise(p, s + t * 101u); all += k; p = p * 2.03f + F3{7.1f, 3.3f, 5.7f}; k *= .5f; } return o / all; }
struct Cell { float gap, plane, luck, face; }; // how far to the border between two blocks; the slanted face of this block; its number
static Cell blocks(F3 p, uint32_t s) // the space broken into blocks, each with a face of its own
{
    const int i = int(floorf(p.x)), j = int(floorf(p.y)), k = int(floorf(p.z)); float a = 9, b = 9; F3 near_{}, next_{}; uint32_t id = 0, id2 = 0;
    for (int dk = -1; dk <= 1; ++dk) for (int dj = -1; dj <= 1; ++dj) for (int di = -1; di <= 1; ++di) { const uint32_t h = lot(i + di, j + dj, k + dk, s); const F3 c{i + di + .15f + .7f * part(h), j + dj + .15f + .7f * part(h * 0x9E3779B1u), k + dk + .15f + .7f * part(h * 0x85EBCA77u)}; const float d = len(p - c); if (d < a) b = a, a = d, next_ = near_, id2 = id, near_ = c, id = h; else if (d < b) b = d, next_ = c, id2 = h; }
    const auto plane = [&](uint32_t h, F3 c) { const float t = part(h * 0xC2B2AE3Du) * 6.2831853f, z = part(h * 0x27D4EB2Fu) * 2 - 1, r = sqrtf(max(0.f, 1 - z * z)); return dot(p - c, F3{cosf(t) * r, sinf(t) * r, z}) + .35f * (part(h * 0x165667B1u) * 2 - 1); };
    const float one = plane(id, near_), two = plane(id2, next_), w = .5f * (1 - sat((b - a) / .22f)); return {b - a, one, part(id * 0x165667B1u) * 2 - 1, mixf(one, two, w)};
}
static float together(float a, float b, float k) { const float h = max(k - fabsf(a - b), 0.f) / k; return max(a, b) + h * h * k * .25f; } // soft: the greater of two (inside is above 0)
static float apart(float a, float b, float k) { return -together(-a, -b, k); }

// ---- what an arch is made of: thick round lines, and one or two openings
struct Lump { F3 a, b; float ra, rb, deep; }; // from a to b, so thick at each end; deep: how much longer it is along the road
struct Hole { float x, wide, high, straight, power, lean, flare, from = -99; }; // its middle, half its width, its height; up to where its walls are upright; how pointed; how far its top leans; how it opens to both sides
struct Rock_ { float big = 1.5f, flutes = .5f, beds = .25f, bed = 1.7f, block = .45f, size = 2.6f, fine = .10f; F3 tilt{.10f, .16f, 1}; }; // metres
struct Design { const char* name; vector<Lump> l; vector<Hole> h; float soft = 4; Rock_ r; uint32_t luck = 1; float down = -12, up = 40, clear_w = 5.2f, clear_h = 6.4f; float moss = .5f, legs = 0, cell = .6f; }; // legs: so many metres higher than it is drawn, all of it on its legs: one can sink it and still drive through
static float rooty(float a, float b, float n) { return powf(powf(fabsf(a), n) + powf(fabsf(b), n), 1 / n); }
constexpr float kDeep = -20; // so far down go the feet of all of them: on a slope, or sunk into the ground, no foot ever ends in the air
static Design stood(Design d) // the drawing with its legs and its feet
{
    for (Lump& l : d.l) for (F3* p : {&l.a, &l.b}) if (p->z > 0) p->z += d.legs; else p->z = kDeep - 2;
    for (Hole& h : d.h) h.high += d.legs, h.straight += d.legs, h.from += h.from < -50 ? 0 : d.legs; d.up += d.legs; d.clear_h += .8f * d.legs; d.down = kDeep; return d;
}
struct Shape {
    const Design& d; F3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f}; F3 tilt;
    explicit Shape(const Design& q) : d(q) { for (const Lump& l : d.l) for (const auto& [p, r] : {pair{l.a, l.ra}, pair{l.b, l.rb}}) for (int k = 0; k < 3; ++k) { const float m = r * (k == 1 ? l.deep : 1) + 3.5f; lo[k] = min(lo[k], p[k] - m); hi[k] = max(hi[k], p[k] + m); } lo.z = d.down; hi.z = min(hi.z, d.up); tilt = unit(d.r.tilt); }
    float body(F3 p) const { float o = -99; for (const Lump& l : d.l) { const F3 ab = l.b - l.a, q = p - l.a; const float t = sat(dot(q, ab) / max(1e-3f, dot(ab, ab))); F3 e = q - ab * t; e.y /= l.deep; o = o < -90 ? mixf(l.ra, l.rb, t) - len(e) : together(o, mixf(l.ra, l.rb, t) - len(e), d.soft); } return o; }
    float hole(const Hole& h, F3 p) const { const float w = h.wide * (1 + h.flare * p.y * p.y / 100), hi_ = h.high * (1 + .5f * h.flare * p.y * p.y / 100), x = p.x - h.x - h.lean * sat(p.z / h.high) + .8f * noise({3.1f, p.y * .13f, p.z * .1f}, d.luck + 9); if (p.z <= h.straight) { if (h.from < -50) return w - fabsf(x); const float q = rooty(x / w, (h.straight - p.z) / (h.straight - h.from), h.power); return (1 - q) * min(w, h.straight - h.from); } const float q = rooty(x / w, (p.z - h.straight) / (hi_ - h.straight), h.power); return (1 - q) * min(w, hi_ - h.straight); } // above 0: air
    float operator()(F3 p) const
    {
        const Rock_& r = d.r; const uint32_t s = d.luck * 1000; const float b0 = body(p); if (b0 < -6) return b0; float f = b0; for (const Hole& h : d.h) f = apart(f, -hole(h, p), 2.2f); if (f > 5) return f; if (f < -5) return f;
        const F3 bent = p + F3{noise(p * .09f, s + 1), noise(p * .09f, s + 2), noise(p * .09f, s + 3)} * 2.8f; f += r.big * many(p * (1 / 10.f), 2, s + 10); // nothing here is finer than two cells of the net: what is finer the pictures show
        if (r.flutes > 0) { const float n = noise({bent.x / 3.0f, bent.y / 3.0f, bent.z / 19}, s + 20), m = noise({bent.x / 6.2f, bent.y / 6.2f, bent.z / 34}, s + 21); f += r.flutes * (.55f * (1 - 2.4f * fabsf(n)) + (1 - 2.4f * fabsf(m)) - .5f); }
        if (r.beds > 0) { const float h = dot(bent, tilt) / r.bed; const float k = floorf(h), t = h - k; const auto out_ = [&](float q) { return part(lot(int(q), 7, 3, s + 31)) * 2 - 1; }; f += r.beds * (mixf(out_(k), out_(k + 1), ease(.62f, 1, t)) + .35f * noise({bent.x / 4, bent.y / 4, h * 1.7f}, s + 32)); } // ledges: each bed stands out by itself
        if (r.block > 0) { const Cell c = blocks({bent.x / r.size, bent.y / r.size, bent.z / (r.size * 1.25f)}, s + 40), e = blocks(bent * (1 / (r.size * .52f)), s + 41); f += r.block * (1.5f * c.face + .55f * e.face); }
        f += r.fine * noise(p * (1 / 1.7f), s + 50);
        for (const Hole& h : d.h) if (h.wide >= 5 && h.from < -50) { const float x = fabsf(p.x - h.x) / d.clear_w, z = max(0.f, p.z - 3.2f) / (d.clear_h - 3.2f); f = min(f, (rooty(x, z, 5) - 1) * 3); } // nothing ever hangs into the road
        return f;
    }
    F3 facing(F3 p, float e = .13f) const { const Shape& f = *this; return unit(F3{f(p - F3{e, 0, 0}) - f(p + F3{e, 0, 0}), f(p - F3{0, e, 0}) - f(p + F3{0, e, 0}), f(p - F3{0, 0, e}) - f(p + F3{0, 0, e})}); } // outwards
};
template <class F> static void all_cores(int n, F f) { atomic<int> next{0}; vector<thread> t; const int c = max(1, min(12, int(thread::hardware_concurrency()) - 4)); for (int k = 0; k < c; ++k) t.emplace_back([&] { for (int i; (i = next++) < n;) f(i); }); for (thread& q : t) q.join(); }

// ---- a net round the shape, its points on the edges of the rock
struct Net { vector<F3> p, n; vector<array<int, 3>> t; };
static Net wrap(const Shape& f, float cell, bool crisp)
{
    const int X = int((f.hi.x - f.lo.x) / cell) + 2, Y = int((f.hi.y - f.lo.y) / cell) + 2, Z = int((f.hi.z - f.lo.z) / cell) + 2; const auto at = [&](int i, int j, int k) { return (size_t(k) * Y + j) * X + i; }; const auto place = [&](int i, int j, int k) { return f.lo + F3{i * cell, j * cell, k * cell}; }; vector<float> v(size_t(X) * Y * Z);
    all_cores(Z, [&](int k) { for (int j = 0; j < Y; ++j) for (int i = 0; i < X; ++i) v[at(i, j, k)] = f(place(i, j, k)); });
    vector<int> of(v.size(), -1); vector<vector<pair<size_t, F3>>> got(Z); static constexpr int E[12][2] = {{0, 1}, {2, 3}, {4, 5}, {6, 7}, {0, 2}, {1, 3}, {4, 6}, {5, 7}, {0, 4}, {1, 5}, {2, 6}, {3, 7}};
    all_cores(Z - 1, [&](int k) { for (int j = 0; j + 1 < Y; ++j) for (int i = 0; i + 1 < X; ++i) { float c[8]; int in = 0; for (int n = 0; n < 8; ++n) c[n] = v[at(i + (n & 1), j + (n >> 1 & 1), k + (n >> 2))], in += c[n] > 0; if (!in || in == 8) continue; F3 mid{}; int m = 0; F3 q[12], w[12]; for (const auto& e : E) { const float a = c[e[0]], b = c[e[1]]; if ((a > 0) == (b > 0)) continue; const F3 pa = place(i + (e[0] & 1), j + (e[0] >> 1 & 1), k + (e[0] >> 2)), pb = place(i + (e[1] & 1), j + (e[1] >> 1 & 1), k + (e[1] >> 2)); float s = 0, t = 1, fa = a; for (int r = 0; r < 5; ++r) { const float h = (s + t) / 2, fh = f(pa + (pb - pa) * h); if ((fh > 0) == (fa > 0)) s = h; else t = h; } q[m] = pa + (pb - pa) * ((s + t) / 2); mid = mid + q[m]; ++m; }
        mid = mid * (1.f / m); F3 o = mid; if (crisp) { float A[3][3]{}, B[3]{}; for (int n = 0; n < m; ++n) { w[n] = f.facing(q[n], .05f); const float g = dot(w[n], q[n] - mid); for (int a = 0; a < 3; ++a) { B[a] += w[n][a] * g; for (int b = 0; b < 3; ++b) A[a][b] += w[n][a] * w[n][b]; } } for (int a = 0; a < 3; ++a) A[a][a] += .09f * m; const auto det = [](const float (&M)[3][3]) { return M[0][0] * (M[1][1] * M[2][2] - M[1][2] * M[2][1]) - M[0][1] * (M[1][0] * M[2][2] - M[1][2] * M[2][0]) + M[0][2] * (M[1][0] * M[2][1] - M[1][1] * M[2][0]); }; const float D = det(A); if (fabsf(D) > 1e-9f) { F3 x; for (int a = 0; a < 3; ++a) { float M[3][3]; memcpy(M, A, sizeof M); for (int b = 0; b < 3; ++b) M[b][a] = B[b]; x[a] = det(M) / D; } const F3 l = place(i, j, k); o = mid + x; for (int a = 0; a < 3; ++a) o[a] = clamp(o[a], l[a] + .02f * cell, l[a] + .98f * cell); } }
        got[k].push_back({at(i, j, k), o}); } });
    Net o; for (const auto& g : got) for (const auto& [a, p] : g) of[a] = int(o.p.size()), o.p.push_back(p);
    const auto quad = [&](size_t a, size_t b, size_t c, size_t d, bool turn) { int q[4] = {of[a], of[b], of[c], of[d]}; if (min({q[0], q[1], q[2], q[3]}) < 0) return; if (turn) swap(q[1], q[3]); if (len(o.p[q[0]] - o.p[q[2]]) <= len(o.p[q[1]] - o.p[q[3]])) o.t.push_back({q[0], q[1], q[2]}), o.t.push_back({q[0], q[2], q[3]}); else o.t.push_back({q[0], q[1], q[3]}), o.t.push_back({q[1], q[2], q[3]}); };
    for (int k = 1; k + 1 < Z; ++k) for (int j = 1; j + 1 < Y; ++j) for (int i = 1; i + 1 < X; ++i) { const bool in = v[at(i, j, k)] > 0; if (in != v[at(i + 1, j, k)] > 0) quad(at(i, j - 1, k - 1), at(i, j, k - 1), at(i, j, k), at(i, j - 1, k), !in); if (in != v[at(i, j + 1, k)] > 0) quad(at(i - 1, j, k - 1), at(i - 1, j, k), at(i, j, k), at(i, j, k - 1), !in); if (in != v[at(i, j, k + 1)] > 0) quad(at(i - 1, j - 1, k), at(i, j - 1, k), at(i, j, k), at(i - 1, j, k), !in); }
    // only the arch itself: no crumb that hangs in the air
    vector<int> up(o.p.size()); iota(up.begin(), up.end(), 0); const function<int(int)> top = [&](int a) { while (up[a] != a) a = up[a] = up[up[a]]; return a; }; for (const auto& t : o.t) for (int k = 0; k < 2; ++k) up[top(t[k])] = top(t[k + 1]); map<int, int> size; for (size_t i = 0; i < up.size(); ++i) ++size[top(int(i))]; int best = -1, most = 0; for (const auto& [a, n] : size) if (n > most) most = n, best = a; vector<int> now(o.p.size(), -1); Net z; for (size_t i = 0; i < o.p.size(); ++i) if (top(int(i)) == best) now[i] = int(z.p.size()), z.p.push_back(o.p[i]); for (const auto& t : o.t) if (now[t[0]] >= 0) z.t.push_back({now[t[0]], now[t[1]], now[t[2]]});
    z.n.resize(z.p.size()); all_cores(int(z.p.size() / 512 + 1), [&](int a) { for (size_t i = size_t(a) * 512; i < min(z.p.size(), size_t(a + 1) * 512); ++i) z.n[i] = f.facing(z.p[i]); }); vector<F3> own(z.p.size()); for (const auto& t : z.t) { const F3 c = cross(z.p[t[1]] - z.p[t[0]], z.p[t[2]] - z.p[t[0]]); for (int k : t) own[k] = own[k] + c; } for (size_t i = 0; i < own.size(); ++i) { own[i] = unit(own[i]); z.n[i] = unit(z.n[i] * .5f + own[i]); } return z;
}
// ---- finding what a ray meets
struct Node { F3 lo; int at; F3 hi; int n; };
struct Tree { vector<Node> B; vector<int> O; vector<array<F3, 3>> E;
    void grow(const vector<F3>& P, const vector<array<int, 3>>& T) { const int N = int(T.size()); O.resize(N); vector<F3> lo(N), hi(N), mid(N); for (int i = 0; i < N; ++i) { O[i] = i; for (int k = 0; k < 3; ++k) lo[i][k] = min({P[T[i][0]][k], P[T[i][1]][k], P[T[i][2]][k]}), hi[i][k] = max({P[T[i][0]][k], P[T[i][1]][k], P[T[i][2]][k]}); mid[i] = (lo[i] + hi[i]) * .5f; } B = {{}}; struct W { int node, a, b; }; vector<W> S{{0, 0, N}};
        while (!S.empty()) { const W w = S.back(); S.pop_back(); F3 l{1e9f, 1e9f, 1e9f}, h{-1e9f, -1e9f, -1e9f}, ml = l, mh = h; for (int i = w.a; i < w.b; ++i) for (int k = 0; k < 3; ++k) l[k] = min(l[k], lo[O[i]][k]), h[k] = max(h[k], hi[O[i]][k]), ml[k] = min(ml[k], mid[O[i]][k]), mh[k] = max(mh[k], mid[O[i]][k]); B[w.node].lo = l; B[w.node].hi = h; if (w.b - w.a <= 4) { B[w.node].at = w.a; B[w.node].n = w.b - w.a; continue; } int ax = 0; for (int k = 1; k < 3; ++k) if (mh[k] - ml[k] > mh[ax] - ml[ax]) ax = k; const int m = (w.a + w.b) / 2; nth_element(O.begin() + w.a, O.begin() + m, O.begin() + w.b, [&](int a, int b) { return mid[a][ax] < mid[b][ax]; }); const int c = int(B.size()); B.push_back({}); B.push_back({}); B[w.node].at = c; B[w.node].n = 0; S.push_back({c, w.a, m}); S.push_back({c + 1, m, w.b}); }
        E.resize(N); for (int i = 0; i < N; ++i) { const auto& t = T[O[i]]; E[i] = {P[t[0]], P[t[1]] - P[t[0]], P[t[2]] - P[t[0]]}; } }
    struct Hit { float t = 1e9f, u = 0, v = 0; int tri = -1; };
    bool meet(F3 o, F3 d, Hit& h, bool any) const { const F3 inv{1 / (fabsf(d.x) < 1e-9f ? 1e-9f : d.x), 1 / (fabsf(d.y) < 1e-9f ? 1e-9f : d.y), 1 / (fabsf(d.z) < 1e-9f ? 1e-9f : d.z)}; int S[64], n = 0; S[n++] = 0; const auto box = [&](const Node& q) { float a = 0, b = h.t; for (int k = 0; k < 3; ++k) { const float x = (q.lo[k] - o[k]) * inv[k], y = (q.hi[k] - o[k]) * inv[k]; a = max(a, min(x, y)); b = min(b, max(x, y)); } return a <= b ? a : 1e9f; };
        while (n) { const Node& q = B[S[--n]]; if (box(q) >= 1e9f) continue; if (q.n) { for (int i = q.at; i < q.at + q.n; ++i) { const auto& e = E[i]; const F3 p = cross(d, e[2]); const float det = dot(e[1], p); if (fabsf(det) < 1e-12f) continue; const float k = 1 / det; const F3 s = o - e[0]; const float u = dot(s, p) * k; if (u < 0 || u > 1) continue; const F3 r = cross(s, e[1]); const float v = dot(d, r) * k; if (v < 0 || u + v > 1) continue; const float t = dot(e[2], r) * k; if (t < 1e-4f || t >= h.t) continue; h = {t, u, v, O[i]}; if (any) return true; } } else { const float a = box(B[q.at]), b = box(B[q.at + 1]); if (a < b) { if (b < 1e9f) S[n++] = q.at + 1; if (a < 1e9f) S[n++] = q.at; } else { if (a < 1e9f) S[n++] = q.at; if (b < 1e9f) S[n++] = q.at + 1; } } } return h.tri >= 0; }
};
#include "arches_designs.inl"
// ---- as the game takes it: every point once for each pair of sides it is seen from. Layout 1 holds the picture from the side it mostly faces (what grows on the rock lies in that one alone, so it is never drawn out), layout 2 the one from the next side
static uint32_t faced(F3 n) { const float s = max(1e-9f, fabsf(n.x) + fabsf(n.y) + fabsf(n.z)); float x = n.x / s, y = n.y / s; const float z = n.z / s; if (z < 0) { const float a = (1 - fabsf(y)) * (x >= 0 ? 1.f : -1.f), b = (1 - fabsf(x)) * (y >= 0 ? 1.f : -1.f); x = a; y = b; } const auto q = [](float v) { return uint32_t(clamp(int(lroundf((v + 1) * 511.5f)), 0, 1023)); }; return 0x80000000u | q(x) | q(y) << 10; }
static uint32_t along(F3 t) { t = unit(t); const auto q = [](float v) { return uint32_t(clamp(int(lroundf((v + 1) * 511.5f)), 0, 1023)); }; return 0xC0000000u | q(t.x) | q(t.y) << 10 | q(t.z) << 20; }
struct Seen { float u, v; F3 way; }; // where a point lies in the picture that is seen along an axis, in metres; and the way to its right
static Seen seen(F3 p, int axis, bool plus) { const F3 w{2.2f * noise(p * .085f, 71u + axis), 2.2f * noise(p * .085f, 81u + axis), 0}; const float s = plus ? 1.f : -1.f; if (axis == 0) return {s * p.y + w.x + .21f * p.z, -p.z + w.y, {0, s, 0}}; if (axis == 1) return {-s * p.x + w.x - .17f * p.z + 5, -p.z + w.y + 3, {-s, 0, 0}}; return {p.x + w.x + 9, -s * p.y + w.y + 4, {1, 0, 0}}; }
struct Point { F3 p; uint32_t n, t, mix; float u1, v1, u2, v2, shade, warm; };
static bool as_piece(const Shape& f, const Net& n, const vector<float>& ao, const vector<float>& edge, vector<Point>& o, vector<array<uint16_t, 3>>& t) // false: more points than a piece may hold
{
    const Design& d = f.d; vector<F3> soft(n.p.size()); all_cores(int(n.p.size() / 512 + 1), [&](int a) { for (size_t i = size_t(a) * 512; i < min(n.p.size(), size_t(a + 1) * 512); ++i) soft[i] = unit(f.facing(n.p[i], 1.5f) + n.n[i] * .15f); }); // the way the rock looks at large: by that its pictures are laid, else they broke at every edge
    map<uint64_t, int> of; bool full = false;
    for (const auto& q : n.t) { F3 m = soft[q[0]] + soft[q[1]] + soft[q[2]]; int a[3] = {0, 1, 2}; sort(a, a + 3, [&](int i, int j) { return fabsf(m[i]) > fabsf(m[j]); }); const int l1 = a[0], l2 = a[1]; const uint32_t key = uint32_t(l1 * 3 + l2) * 4 + (m[l1] > 0) + 2 * (m[l2] > 0); array<uint16_t, 3> c{};
        for (int k = 0; k < 3; ++k) { const int i = q[k]; const auto [it, fresh] = of.try_emplace(uint64_t(key) << 32 | uint32_t(i), int(o.size())); if (fresh) { const F3 g = n.n[i], p = n.p[i]; const Seen A = seen(p, l1, m[l1] > 0), B = seen(p, l2, m[l2] > 0); const auto much = [](float v) { return powf(sat((fabsf(v) - .5773f) / .4227f), .8f) + 1e-4f; }; float w1 = much(soft[i][l1]), w2 = much(soft[i][l2]); const float all = w1 + w2; w1 /= all; w2 /= all; F3 way = A.way * w1 + B.way * w2; way = way - g * dot(way, g); if (len(way) < 1e-3f) way = B.way - g * dot(B.way, g);
                const float green = d.moss * ease(.55f, .86f, g.z + .22f * many(p * .19f, 2, 91)) * ease(.52f, .80f, ao[i]) * ease(1, 4, p.z + 2 * noise(p * .3f, 92)); const float rock_ = 1 - sat(green); const auto by = [](float v) { return uint32_t(clamp(int(lroundf(255 * v)), 0, 255)); };
                const float shade = float(rock::rock_light(p.x + 310, p.y + 170, p.z)) * (.60f + .46f * ao[i]) * (1 + .10f * edge[i]), warm = float(rock::noise((p.x + 310) / 26 + p.z / 31, (p.y + 170) / 26 - p.z / 29, 25)); o.push_back({p, faced(g), along(way), by(w1 * rock_) | by(w2 * rock_) << 8 | by(1 - rock_) << 16 | 0xFF000000u, A.u, A.v, B.u, B.v, shade, warm}); }
            if (it->second > 65534) full = true; c[k] = uint16_t(it->second); } t.push_back(c); }
    // triangles that lie side by side stand one after the other: along a curve that fills the space
    const auto place = [&](const array<uint16_t, 3>& q) { const F3 c = (o[q[0]].p + o[q[1]].p + o[q[2]].p) * (1 / 3.f); uint32_t h = 0; for (int b = 5; b >= 0; --b) for (int k = 0; k < 3; ++k) h = h << 1 | (uint32_t((c[k] + 64) / 2) >> b & 1); return h; }; stable_sort(t.begin(), t.end(), [&](const auto& a, const auto& b) { return place(a) < place(b); });
    return !full;
}
static F3 toss(int i, int n, F3 f, uint32_t s) { const float u = (i + .5f) / n, t = 2.39996323f * i + part(lot(i, 3, 5, s)) * 6.28f, r = sqrtf(u), z = sqrtf(max(0.f, 1 - u)); const F3 a = unit(fabsf(f.z) < .9f ? cross(f, F3{0, 0, 1}) : cross(f, F3{1, 0, 0})), b = cross(f, a); return a * (r * cosf(t)) + b * (r * sinf(t)) + f * z; }
struct Made { vector<Point> p; vector<array<uint16_t, 3>> t; Net net, firm; vector<float> ao, edge; };
static bool make(const Design& drawn, Made& o)
{
    const Design d = stood(drawn); const Shape f(d); o.net = wrap(f, d.cell, true); const Net& n = o.net; if (n.t.empty()) return false; Tree tree; tree.grow(n.p, n.t);
    // how much of the sky each point sees (the ground takes some of it, too), and whether it stands out or lies in a corner
    o.ao.resize(n.p.size()); o.edge.resize(n.p.size()); constexpr int R = 72;
    all_cores(int(n.p.size() / 256 + 1), [&](int a) { for (size_t i = size_t(a) * 256; i < min(n.p.size(), size_t(a + 1) * 256); ++i) {
        float free_ = 0; for (int r = 0; r < R; ++r) { const F3 way = toss(r, R, n.n[i], uint32_t(i)); Tree::Hit h; h.t = 14; if (way.z < -.05f) h.t = min(h.t, max(.1f, n.p[i].z / -way.z)); free_ += tree.meet(n.p[i] + n.n[i] * .06f, way, h, true) ? sat(h.t / 14) * .7f : way.z < -.05f ? .35f + .3f * sat(h.t / 14) : 1; }
        o.ao[i] = free_ / R; o.edge[i] = clamp((f(n.p[i] + n.n[i] * -.7f) - .7f) * -1.f, -1.f, 1.f); } });
    if (!as_piece(f, n, o.ao, o.edge, o.p, o.t) || o.t.size() > 65535) return false;
    o.firm = wrap(f, max(1.5f, d.cell * 3.4f), true); return !o.firm.t.empty();
}
}
