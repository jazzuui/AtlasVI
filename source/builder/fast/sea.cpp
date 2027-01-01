// sea.dll: the sea round the land of ANY map: how deep it is, its colour, how strong it moves, the waves that roll in on the beaches, and the user's own places in it (calm water, coloured water).
// The land: all.h (one height a metre, WA x HA points, first row south, corner WX, WY) and the strokes of a plan on it. The sea's pictures: 32 x 66 squares of SQ metres (768 for the big ground: 24,576 x 50,688 m), their north-west corner at OX, TOP.
#define NOMINMAX
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <numeric>
#include <thread>
#include <unordered_map>
#include <vector>
using namespace std;
static const int WA = 24576, HA = 24576, W4 = WA / 4, H4 = HA / 4; static const double WX = -10240, WY = -11264, TOP = 26368, SQ = 768, SPAN = 32 * SQ; static const float FLAT = -60; // the big base (Empty Canvas): one flat sea bed, so no file of the land is needed
template <class F> static void par(int n, F f) { atomic<int> next{0}; const int c = (int)min(20u, max(1u, thread::hardware_concurrency())); vector<thread> t; for (int k = 0; k < min(c, n); ++k) t.emplace_back([&] { for (int i; (i = next++) < n;) f(i); }); for (auto& x : t) x.join(); }
static double ss(double a, double b, double v) { const double t = min(1.0, max(0.0, (v - a) / (b - a))); return t * t * (3 - 2 * t); }
static double soft(double v) { const double t = min(1.0, max(0.0, v)); return t * t * (3 - 2 * t); }
struct Zone { double kind, x, y, r, soft, k, c[3]; };                                                    // kind 0 calm, 1 colour, 2 waves; c: the colour the eye sees over deep water (linear light); for waves how high (0..1) and which roll in on the beaches (-1 as the shore wants, 0 none, 1 small, 2 as usual, 3 big)
struct Two { double g[3], e[3]; };                                                                       // glow, dimming a metre
struct Point { double x, y, dx, dy, along, out; };
struct Wave { int kind; vector<Point> p; };
struct Sea {
  vector<float> h, d; vector<int32_t> at; vector<float> add; double OX = 0; bool calm = true, lake = false, live = false; /* live: a lake may be younger than the metres to the land */ vector<Zone> zones; vector<double> noise; vector<Two> ramp; vector<uint8_t> land16; vector<double> shut; vector<Wave> waves; vector<double> away; vector<uint8_t> inland;                                                        // inland: 2 where the water is a lake (and on the land beside it), empty: no lake anywhere
  vector<int32_t> lat; vector<float> lift; // lakes above the sea: the fields of 64 m that have one, and how much higher than the sea its water stands, for each square of 4 m (0: no lake)
  float up(double x, double y) const { if (lat.empty()) return 0; const int i = (int)floor((x - WX) / 4), j = (int)floor((y - WY) / 4); if (i < 0 || j < 0 || i >= W4 || j >= H4) return 0; const int f = lat[(size_t)(j >> 4) * (WA / 64) + (i >> 4)]; return f < 0 ? 0 : lift[256 * (size_t)f + 16 * (j & 15) + (i & 15)]; }
  float ground(int x, int y) const {
    const int i = x - (int)WX, j = y - (int)WY; if (i < 0 || j < 0 || i >= WA || j >= HA) { const double o = max(max(WX - x, 0.0), x - WX - WA) + max(max(WY - y, 0.0), y - WY - HA); return (float)max(-307.2, -70 - .25 * o); }
    float v = FLAT; const int f = at[(j >> 6) * (WA / 64) + (i >> 6)]; if (f >= 0) v += add[4096 * (int64_t)f + 64 * (j & 63) + (i & 63)]; return v;
  }
  double nz(double x, double y, double s) const {
    double u = (x + 13312) / s, v = (y + 9216) / s; const int64_t i = (int64_t)u, j = (int64_t)v; u -= i; v -= j; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    auto g = [&](int64_t a, int64_t b) { int64_t q = (b * 71 + a * 13 + ((a * b) % 7 + 7) % 7) % 8580; return noise[(size_t)(q < 0 ? q + 8580 : q)]; };
    return (g(i, j) * (1 - u) + g(i + 1, j) * u) * (1 - v) + (g(i, j + 1) * (1 - u) + g(i + 1, j + 1) * u) * v;
  }
  double edge(double x) const { return max(1 - ss(OX + 16, OX + 170, x), ss(OX + SPAN - 170, OX + SPAN - 16, x)); }
  double deep(double x, double z) const { const double e = edge(x); return e == 0 ? z : z * (1 - e) + min(z, -45.0) * e; }
  double dist(double x, double y) const { const int i = (int)floor((x - WX) / 4), j = (int)floor((y - WY) / 4), v = min(H4 - 1, max(0, j)); return d[(size_t)v * W4 + min(W4 - 1, max(0, i))] + 4.0 * abs(j - v); }
  double inland_by(double x, double y) const { // metres from a place on land to the nearest water, 0 on water, 24 where there is none so near
    const int i = (int)floor((x - WX) / 4), j = (int)floor((y - WY) / 4); const auto wet = [&](int a, int b) { return a < 0 || b < 0 || a >= W4 || b >= H4 || h[(size_t)b * W4 + a] <= .3f; }; if (wet(i, j)) return 0;
    double o = 24; for (int b = -6; b <= 6; ++b) for (int a = -6; a <= 6; ++a) if (const double m = 4 * sqrt((double)(a * a + b * b)); m < o && wet(i + a, j + b)) o = m; return o;
  }
  bool lake_at(double x, double y) const { const int i = (int)floor((x - WX) / 4), j = (int)floor((y - WY) / 4); return !inland.empty() && i >= 0 && j >= 0 && i < W4 && j < H4 && inland[(size_t)j * W4 + i] == 2; }
  bool land(double x, double y) const { const int u = (int)floor((x - WX) / 16), v = (int)floor((y - WY) / 16); return u >= 0 && v >= 0 && u < W4 / 4 && v < H4 / 4 && land16[(size_t)v * (W4 / 4) + u]; }
  static double in(const Zone& z, double x, double y) { const double q = hypot(x - z.x, y - z.y) / z.r; if (q >= 1) return 0; const double s = min(1.0, max(0.0, z.soft)), a = 1 - s; return z.k * (q <= a ? 1.0 : 1 - soft((q - a) / max(1e-9, s))); }
  void colour(double x, double y, double g[3], double e[3]) const {
    double q = dist(x, y); const double z = q < 3500 ? ground((int)floor(x), (int)floor(y)) - up(x, y) : -70.0; if (z > -40 && z < 0) q = min(q, 34 * -z);
    q *= .72 + .3 * nz(x, y, 900) + .26 * nz(x, y, 260); const double o = edge(x); q = q * (1 - o) + max(q, 2500.0) * o; const Two& c = ramp[(size_t)min(4000.0, floor(max(0.0, q) / 2))]; for (int k = 0; k < 3; ++k) g[k] = c.g[k], e[k] = c.e[k];
    // coloured water: what the eye sees over deep water is glow / dimming; that and the dimming's size go over evenly, so a soft edge looks soft
    for (const Zone& s : zones) if (s.kind == 1) if (const double w = in(s, x, y); w > 0) for (int k = 0; k < 3; ++k) { static const double DIM[3] = {.62, .46, .44}; const double r = g[k] / e[k] * (1 - w) + s.c[k] * w; e[k] = exp(log(e[k]) * (1 - w) + log(DIM[k]) * w); g[k] = r * e[k]; }
  }
};
// ---- the blocks of the picture kinds
static const int STEP16[16] = {0, 4, 9, 13, 17, 21, 26, 30, 34, 38, 43, 47, 51, 55, 60, 64};
static int half(double v) { v = max(v, 6.2e-5); const double e = floor(log2(v)); return (int)min(0x7BFF * 1.0, max(0.0, (e + 15) * 1024 + nearbyint((v / exp2(e) - 1) * 1024))); }
static int q10(double v) { return (int)max(0.0, min(1023.0, nearbyint((half(v) * 64 / 31.0 * 1024 - 0x8000) / 65536))); }
struct Bits { uint64_t w[2] = {0, 0}; void put(int at, uint64_t v) { w[at >> 6] |= v << (at & 63); if ((at & 63) > 50 && at < 64) w[1] |= v >> (64 - (at & 63)); } };
static void bc6(const double px[16][3], uint8_t* out) { // two end colours, 16 steps along the part of light that changes most (green, if none changes more)
  int c = 1; double most = -1; int lo = 0, hi = 0; for (const int k : {1, 0, 2}) { int a = 0, b = 0; for (int i = 1; i < 16; ++i) { if (px[i][k] < px[a][k]) a = i; if (px[i][k] > px[b][k]) b = i; } const double r = log(max(px[b][k], 6.2e-5) / max(px[a][k], 6.2e-5)); if (r > most * 1.5 + 1e-12 || k == 1) most = r, c = k, lo = a, hi = b; }
  int a[3], b[3], ix[16]; for (int k = 0; k < 3; ++k) a[k] = q10(px[lo][k]), b[k] = q10(px[hi][k]); const int la = half(px[lo][c]), lb = half(px[hi][c]);
  for (int i = 0; i < 16; ++i) { ix[i] = 0; if (la != lb) { const int h = half(px[i][c]); double best = 1e18; for (int k = 0; k < 16; ++k) { const double v = fabs(la + (lb - la) * STEP16[k] / 64.0 - h); if (v < best) best = v, ix[i] = k; } } }
  if (ix[0] > 7) { for (int k = 0; k < 3; ++k) swap(a[k], b[k]); for (int& i : ix) i = 15 - i; }
  Bits v; v.put(0, 3); int p = 5; for (int k = 0; k < 3; ++k, p += 10) v.put(p, a[k]); for (int k = 0; k < 3; ++k, p += 10) v.put(p, b[k]); v.put(65, ix[0]); p = 68; for (int i = 1; i < 16; ++i, p += 4) v.put(p, ix[i]); memcpy(out, v.w, 16);
}
static int c565(const double* c) { return (int)nearbyint(c[0] * 31) << 11 | (int)nearbyint(c[1] * 63) << 5 | (int)nearbyint(c[2] * 31); }
static void bc1(const double C[16][3], uint8_t* out) {
  const double *a = C[0], *b = C[0]; for (int i = 1; i < 16; ++i) { if (lexicographical_compare(C[i], C[i] + 3, a, a + 3)) a = C[i]; if (lexicographical_compare(b, b + 3, C[i], C[i] + 3)) b = C[i]; }
  int va = c565(a), vb = c565(b); uint16_t e[2]; uint32_t w = 0;
  if (va != vb) { if (vb < va) swap(va, vb), swap(a, b); double n = 0; for (int k = 0; k < 3; ++k) n += (b[k] - a[k]) * (b[k] - a[k]); static const uint32_t M[4] = {1, 3, 2, 0}; for (int i = 0; i < 16; ++i) { double t = 0; for (int k = 0; k < 3; ++k) t += (C[i][k] - a[k]) * (b[k] - a[k]); t = n ? t / n : 0; w |= M[(int)min(3.0, max(0.0, nearbyint(t * 3)))] << (2 * i); } }
  e[0] = (uint16_t)(va == vb ? va : vb); e[1] = (uint16_t)(va == vb ? vb : va); memcpy(out, e, 4); memcpy(out + 4, &w, 4);
}
static void bc7(const int D[16][4], uint8_t* out) { // mode 6 only
  struct End { int c, q[4], p, r[4]; }; auto ends = [](const int* e) { End best{INT_MAX}; for (int p = 0; p < 2; ++p) { End n{0, {}, p, {}}; for (int k = 0; k < 4; ++k) { n.q[k] = max(0, min(127, (int)floor((e[k] - p + 1) / 2.0))); n.r[k] = 2 * n.q[k] + p; n.c += (e[k] - n.r[k]) * (e[k] - n.r[k]); } if (n.c < best.c) best = n; } return best; };
  int pair[2][2][4]; for (int k = 0; k < 4; ++k) { pair[0][0][k] = 255; pair[0][1][k] = 0; for (int i = 0; i < 16; ++i) pair[0][0][k] = min(pair[0][0][k], D[i][k]), pair[0][1][k] = max(pair[0][1][k], D[i][k]); }
  int far_ = -1, fi = 0, fj = 0; for (int i = 0; i < 16; ++i) for (int j = i + 1; j < 16; ++j) { int s = 0; for (int k = 0; k < 4; ++k) s += (D[i][k] - D[j][k]) * (D[i][k] - D[j][k]); if (s >= far_) far_ = s, fi = i, fj = j; } memcpy(pair[1][0], D[fi], 16); memcpy(pair[1][1], D[fj], 16);
  int64_t best = INT64_MAX; End b0{}, b1{}; int bi[16]{};
  for (auto& q : pair) { int a[4], b[4]; memcpy(a, q[0], 16); memcpy(b, q[1], 16);
    for (int round = 0; round < 3; ++round) {
      const End x = ends(a), y = ends(b); int P[16][4], I[16]; for (int s = 0; s < 16; ++s) for (int k = 0; k < 4; ++k) P[s][k] = ((64 - STEP16[s]) * x.r[k] + STEP16[s] * y.r[k] + 32) >> 6; int64_t cost = 0;
      for (int i = 0; i < 16; ++i) { int c = INT_MAX; for (int s = 0; s < 16; ++s) { int t = 0; for (int k = 0; k < 4; ++k) t += (D[i][k] - P[s][k]) * (D[i][k] - P[s][k]); if (t < c) c = t, I[i] = s; } cost += c; }
      if (cost < best) best = cost, b0 = x, b1 = y, memcpy(bi, I, sizeof bi);
      double s0 = 0, s1 = 0, s2 = 0; for (const int i : I) { const double t = STEP16[i] / 64.0; s0 += (1 - t) * (1 - t); s1 += t * t; s2 += t * (1 - t); } const double det = s0 * s1 - s2 * s2; if (fabs(det) < 1e-6) break;
      for (int k = 0; k < 4; ++k) { double m0 = 0, m1 = 0; for (int i = 0; i < 16; ++i) { const double t = STEP16[I[i]] / 64.0; m0 += (1 - t) * D[i][k]; m1 += t * D[i][k]; } a[k] = (int)max(0.0, min(255.0, nearbyint((m0 * s1 - m1 * s2) / det))); b[k] = (int)max(0.0, min(255.0, nearbyint((m1 * s0 - m0 * s2) / det))); }
    } }
  if (bi[0] >= 8) { swap(b0, b1); for (int& i : bi) i = 15 - i; }
  Bits v; v.put(0, 1 << 6); int n = 7; for (int k = 0; k < 4; ++k) { v.put(n, b0.q[k]); n += 7; v.put(n, b1.q[k]); n += 7; } v.put(n++, b0.p); v.put(n++, b1.p); for (int i = 0; i < 16; ++i) { v.put(n, bi[i]); n += i ? 4 : 3; } memcpy(out, v.w, 16);
}
// ---- how strong the sea moves: metres from the shore: strength, kind, third number (the middle values of the game's own sea)
struct Row { double d, v[3]; }; typedef Row Table[10];
static const Table OPEN = {{0, {.33, .60, .50}}, {60, {.35, .62, .50}}, {150, {.40, .88, .50}}, {300, {.50, .95, .50}}, {600, {.61, .99, .50}}, {1000, {.81, 1.0, .60}}, {2000, {.97, 1.0, .60}}, {3500, {1.0, 1.0, .66}}, {6000, {1.0, 1.0, .75}}, {1e9, {1.0, 1.0, .75}}};
static const Table HALF = {{0, {.28, .48, .58}}, {60, {.34, .55, .58}}, {150, {.39, .80, .60}}, {300, {.48, .88, .62}}, {600, {.52, .89, .64}}, {1000, {.60, .92, .62}}, {2000, {.90, 1.0, .60}}, {3500, {1.0, 1.0, .66}}, {6000, {1.0, 1.0, .75}}, {1e9, {1.0, 1.0, .75}}};
static const Table CLOSED = {{0, {.03, .40, .63}}, {60, {.07, .45, .63}}, {150, {.16, .58, .65}}, {300, {.36, .70, .68}}, {600, {.42, .80, .72}}, {1000, {.46, .88, .74}}, {2000, {.70, .95, .70}}, {3500, {1.0, 1.0, .66}}, {6000, {1.0, 1.0, .75}}, {1e9, {1.0, 1.0, .75}}};
static const Table LAKE = {{0, {.00, .35, .63}}, {60, {.04, .40, .63}}, {150, {.10, .50, .65}}, {300, {.18, .60, .66}}, {600, {.24, .66, .68}}, {1e9, {.28, .70, .70}}, {1e10, {.28, .70, .70}}, {1e11, {.28, .70, .70}}, {1e12, {.28, .70, .70}}, {1e13, {.28, .70, .70}}};
static const Table HIGH = {{0, {.02, .37, .63}}, {30, {.06, .40, .63}}, {60, {.10, .44, .63}}, {150, {.15, .52, .65}}, {300, {.20, .60, .66}}, {600, {.25, .66, .68}}, {1e9, {.28, .70, .70}}, {1e10, {.28, .70, .70}}, {1e11, {.28, .70, .70}}, {1e12, {.28, .70, .70}}}; // the lakes above the sea: with the numbers of a pond they lay there like glass
static void from(const Table& T, double d, double* o) { for (int i = 0; i < 9; ++i) if (d <= T[i + 1].d) { const double t = (max(d, 0.0) - T[i].d) / (T[i + 1].d - T[i].d); for (int k = 0; k < 3; ++k) o[k] = T[i].v[k] + (T[i + 1].v[k] - T[i].v[k]) * t; return; } }
// Lakes: water that has no way to the open sea (the squares of 4 m, over their sides). The land takes over what its nearest water is, 64 m far, so that the dots of 16 m beside a lake are calm as well.
// A river mouth or a lagoon that is open to the sea is no lake: closed() looks after those.
static void lakes(Sea& s) {
  vector<vector<pair<int, int>>> rows(H4); par(H4, [&](int j) { const float* h = &s.h[(size_t)j * W4]; for (int i = 0; i < W4;) { if (h[i] > .3f) { ++i; continue; } const int a = i; while (i < W4 && h[i] <= .3f) ++i; rows[j].push_back({a, i}); } });
  vector<int> first(H4 + 1); for (int j = 0; j < H4; ++j) first[j + 1] = first[j] + (int)rows[j].size(); const int sea = first[H4]; vector<int> up(sea + 1); iota(up.begin(), up.end(), 0);
  auto root = [&](int k) { while (up[k] != k) k = up[k] = up[up[k]]; return k; }; auto join = [&](int a, int b) { a = root(a); b = root(b); if (a != b) up[min(a, b)] = max(a, b); };
  for (int j = 0; j < H4; ++j) { size_t o = 0; for (size_t k = 0; k < rows[j].size(); ++k) { const auto [a, b] = rows[j][k]; if (!j || j == H4 - 1 || !a || b == W4) join(first[j] + (int)k, sea); if (!j) continue; const auto& p = rows[j - 1]; while (o < p.size() && p[o].second <= a) ++o; for (size_t q = o; q < p.size() && p[q].first < b; ++q) join(first[j] + (int)k, first[j - 1] + (int)q); } }
  s.inland.clear(); bool any = false; for (int k = 0; k < sea; ++k) any |= root(k) != sea; if (!any) return;
  vector<uint8_t> m((size_t)W4 * H4); for (int j = 0; j < H4; ++j) for (size_t k = 0; k < rows[j].size(); ++k) memset(&m[(size_t)j * W4 + rows[j][k].first], root(first[j] + (int)k) == sea ? 1 : 2, rows[j][k].second - rows[j][k].first);
  vector<vector<int>> rim(H4); par(H4, [&](int j) { for (int i = 0; i < W4; ++i) { const int k = j * W4 + i; if (!m[k] && ((i && m[k - 1]) || (i + 1 < W4 && m[k + 1]) || (j && m[k - W4]) || (j + 1 < H4 && m[k + W4]))) rim[j].push_back(k); } });
  vector<int> now; for (auto& v : rim) now.insert(now.end(), v.begin(), v.end());
  for (int step = 0; step < 16 && !now.empty(); ++step) { // a ring of 4 m after the other; where two waters meet the lake wins
    vector<uint8_t> what(now.size()); for (size_t q = 0; q < now.size(); ++q) { const int k = now[q], i = k % W4, j = k / W4; uint8_t v = 0; if (i) v = max(v, m[k - 1]); if (i + 1 < W4) v = max(v, m[k + 1]); if (j) v = max(v, m[k - W4]); if (j + 1 < H4) v = max(v, m[k + W4]); what[q] = v; }
    for (size_t q = 0; q < now.size(); ++q) m[now[q]] = what[q]; vector<int> next; for (const int k : now) { const int i = k % W4, j = k / W4; for (const int n : {i ? k - 1 : -1, i + 1 < W4 ? k + 1 : -1, j ? k - W4 : -1, j + 1 < H4 ? k + W4 : -1}) if (n >= 0 && !m[n]) m[n] = 9, next.push_back(n); } for (const int n : next) m[n] = 0; now = move(next); }
  s.inland = move(m);
}
static double DIR_[16][2]; static const int NW = (int)SPAN / 128, NH = 66 * (int)SQ / 128; // a 128 m grid over the frame
static void closed(Sea& s) { // how many of 16 ways end on land within 3 km (mean of the water squares among 5 x 5; 16 where there are none)
  for (int k = 0; k < 16; ++k) DIR_[k][0] = cos(k * 3.14159265358979323846 / 8), DIR_[k][1] = sin(k * 3.14159265358979323846 / 8);
  vector<int> n(NW * NH); par(NH, [&](int j) { const double y = TOP - (j + .5) * 128; for (int i = 0; i < NW; ++i) { const double x = s.OX + (i + .5) * 128; int c = 0; if (s.land(x, y)) c = -1; else if (y > WY - 3100 && y < WY + 4 * H4 + 3100) for (auto& v : DIR_) for (int a = 0; a < 3000; a += 48) if (s.land(x + v[0] * a, y + v[1] * a)) { ++c; break; } n[j * NW + i] = c; } });
  s.shut.assign(NW * NH, 16.0); for (int j = 0; j < NH; ++j) for (int i = 0; i < NW; ++i) { double t = 0; int c = 0; for (int y = max(0, j - 2); y < min(NH, j + 3); ++y) for (int x = max(0, i - 2); x < min(NW, i + 3); ++x) if (n[y * NW + x] >= 0) t += n[y * NW + x], ++c; if (c) s.shut[j * NW + i] = t / c; }
}
static void level(double v, double* o) { // the three numbers of water that moves v strong (0 a pond .. 1 the open ocean), as the game's own sea has them together
  static const double T[9][3] = {{0, .35, .63}, {.33, .60, .50}, {.35, .62, .50}, {.40, .88, .50}, {.50, .95, .50}, {.61, .99, .50}, {.81, 1.0, .60}, {.97, 1.0, .60}, {1.0, 1.0, .70}}; v = min(1.0, max(0.0, v)); int i = 0; while (i < 7 && v > T[i + 1][0]) ++i; const double t = (v - T[i][0]) / (T[i + 1][0] - T[i][0]); for (int k = 0; k < 3; ++k) o[k] = T[i][k] + (T[i + 1][k] - T[i][k]) * t;
}
static void strength(const Sea& s, double x, double y, double* o) {
  double q = s.dist(x, y); if (q > 0) q *= .8 + .4 * s.nz(x, y, 900); const double e = s.edge(x); q = q * (1 - e) + max(q, 700.0) * e;
  if (s.up(x, y) > 0) { const double d = s.dist(x, y); from(HIGH, d > 0 || !s.live ? d : 30, o); } else if (s.lake_at(x, y)) from(LAKE, s.dist(x, y), o); // calm with the switch on and off; the user's own places come after this
  else if (!s.calm) { from(OPEN, 1e8, o); } else {
    const double u = (x - s.OX) / 128 - .5, v = (TOP - y) / 128 - .5; const int i = (int)floor(u), j = (int)floor(v); const double a = u - i, b = v - j; auto g = [&](int p, int r) { return s.shut[min(NH - 1, max(0, r)) * NW + min(NW - 1, max(0, p))]; };
    const double n = ((g(i, j) * (1 - a) + g(i + 1, j) * a) * (1 - b) + (g(i, j + 1) * (1 - a) + g(i + 1, j + 1) * a) * b) * (1 - e); static const struct { double n; const Table* t; } L[6] = {{0, &OPEN}, {6, &OPEN}, {9, &HALF}, {12.5, &CLOSED}, {15.5, &LAKE}, {16.01, &LAKE}};
    double p[3], r[3]; for (int k = 0; k < 5; ++k) if (n <= L[k + 1].n) { const double t = L[k].t == L[k + 1].t ? 0 : (n - L[k].n) / (L[k + 1].n - L[k].n); from(*L[k].t, q, p); from(*L[k + 1].t, q, r); for (int c = 0; c < 3; ++c) o[c] = p[c] + (r[c] - p[c]) * t; break; }
  }
  for (const Zone& z : s.zones) if (z.kind != 1) if (const double w = Sea::in(z, x, y); w > 0) { double to[3]; level(z.kind == 0 ? 0 : z.c[0], to); for (int k = 0; k < 3; ++k) o[k] += (to[k] - o[k]) * w; }
  if (const double m = s.up(x, y) > 0 ? 0 : s.inland_by(x, y); m > 2) o[0] *= 1 - ss(2, 18, m); // On land the sea stands still, as it does in the game's own picture: waves that went on under low land came up through it in a storm. The first metres keep theirs, so they still run up a beach
}
// ---- the waves that roll in on the beaches
typedef vector<pair<double, double>> Line;
static vector<Line> lines(const Sea& s) { // the water's edge (.3 m) as closed lines, land on the left
  auto at = [&](int i, int j) { return i < 0 || j < 0 || i >= W4 || j >= H4 ? -70.f : s.h[(size_t)j * W4 + i]; }; auto key = [](int i, int j, int e) { return ((uint64_t)(j + 1) * (W4 + 2) + (i + 1)) * 2 + e; };
  unordered_map<uint64_t, uint64_t> next; unordered_map<uint64_t, pair<double, double>> where; vector<uint64_t> order;
  auto put = [&](int i, int j, int e) { const uint64_t k = key(i, j, e); if (!where.count(k)) { const float a = at(i, j), b = e ? at(i, j + 1) : at(i + 1, j); float t = (.3f - a) / (b - a); if (!(t > .02f)) t = .02f; if (t > .98f) t = .98f; where[k] = {WX + 4 * (i + .5 + (e ? 0 : t)), WY + 4 * (j + .5 + (e ? t : 0))}; } return k; };
  for (int j = -1; j < H4; ++j) for (int i = -1; i < W4; ++i) {
    const int m = (at(i, j) > .3f) | (at(i + 1, j) > .3f) << 1 | (at(i + 1, j + 1) > .3f) << 2 | (at(i, j + 1) > .3f) << 3; if (m == 0 || m == 15) continue;
    auto S = [&] { return put(i, j, 0); }; auto E = [&] { return put(i + 1, j, 1); }; auto N = [&] { return put(i, j + 1, 0); }; auto O = [&] { return put(i, j, 1); }; auto go = [&](uint64_t p, uint64_t q) { next[p] = q; order.push_back(p); };
    switch (m) { case 1: go(S(), O()); break; case 2: go(E(), S()); break; case 3: go(E(), O()); break; case 4: go(N(), E()); break; case 6: go(N(), S()); break; case 7: go(N(), O()); break; case 8: go(O(), N()); break; case 9: go(S(), N()); break; case 11: go(E(), N()); break; case 12: go(O(), E()); break; case 13: go(S(), E()); break; case 14: go(O(), S()); break; case 5: go(S(), O()); go(N(), E()); break; case 10: go(E(), S()); go(O(), N()); break; }
  }
  vector<Line> out; for (const uint64_t first : order) { if (!next.count(first)) continue; Line l; for (uint64_t k = first;;) { auto it = next.find(k); if (it == next.end()) break; l.push_back(where[k]); k = it->second; next.erase(it); if (k == first) break; } if (l.size() >= 40) out.push_back(move(l)); }
  return out;
}
static Line even(const Line& p, double step) { Line q = p; q.push_back(p[0]); vector<double> c{0}; for (size_t i = 0; i + 1 < q.size(); ++i) c.push_back(c.back() + hypot(q[i + 1].first - q[i].first, q[i + 1].second - q[i].second)); const int n = max(8, (int)nearbyint(c.back() / step)); Line o; size_t i = 0; for (int k = 0; k < n; ++k) { const double s = c.back() * k / n; while (c[i + 1] < s) ++i; const double w = c[i + 1] - c[i], f = (s - c[i]) / (w ? w : 1); o.push_back({q[i].first + (q[i + 1].first - q[i].first) * f, q[i].second + (q[i + 1].second - q[i].second) * f}); } return o; }
static Line soften(Line p, double sigma, double step) { int r = max(1, (int)nearbyint(sigma / step * .87)); const int n = (int)p.size(); if (2 * r + 1 >= n) r = (n - 2) / 2; for (int z = 0; z < 3; ++z) { Line o(n); double a = 0, b = 0; for (int k = -r; k <= r; ++k) a += p[((k % n) + n) % n].first, b += p[((k % n) + n) % n].second; for (int i = 0; i < n; ++i) { o[i] = {a / (2 * r + 1), b / (2 * r + 1)}; const auto &u = p[(i + r + 1) % n], &v = p[((i - r) % n + n) % n]; a += u.first - v.first; b += u.second - v.second; } p = move(o); } return p; }
static Line left(const Line& p) { const size_t n = p.size(); Line o; for (size_t i = 0; i < n; ++i) { const auto &a = p[(i + n - 1) % n], &b = p[(i + 1) % n]; const double x = b.first - a.first, y = b.second - a.second, m = hypot(x, y); o.push_back({-y / (m ? m : 1), x / (m ? m : 1)}); } return o; }
static vector<Point> thin(const vector<Point>& c) { vector<size_t> o{0}; for (size_t z = 1; z + 1 < c.size(); ++z) { const Point &a = c[o.back()], &b = c[z + 1]; double m = hypot(b.x - a.x, b.y - a.y), off = 0; const double w = m; m = m ? m : 1; for (size_t k = o.back(); k <= z; ++k) off = max(off, fabs((c[k].x - a.x) * (b.y - a.y) - (c[k].y - a.y) * (b.x - a.x)) / m); if (off > .35 || w > 25 || a.dx * b.dx + a.dy * b.dy < .985 || fabs(b.out - a.out) > 4) o.push_back(z); } o.push_back(c.size() - 1); vector<Point> r; for (const size_t k : o) r.push_back(c[k]); return r; }
static void plan(Sea& s) {
  static const double STEP = 5; s.waves.clear();
  for (const Line& L : lines(s)) {
    double area = 0, len = 0; for (size_t i = 0; i < L.size(); ++i) { const auto &u = L[i], &v = L[(i + 1) % L.size()]; area += (u.first * v.second - v.first * u.second) / 2; if (i + 1 < L.size()) len += hypot(v.first - u.first, v.second - u.second); } if (area <= 0 || len <= 500) continue;
    const Line p = soften(even(L, STEP), 9, STEP), d0 = left(p), d1 = left(soften(p, 45, STEP)); const int n = (int)p.size(); Line D(n); for (int i = 0; i < n; ++i) { const double x = .25 * d0[i].first + .75 * d1[i].first, y = .25 * d0[i].second + .75 * d1[i].second, m = hypot(x, y); D[i] = {x / (m ? m : 1), y / (m ? m : 1)}; }
    vector<int> kind(n), K(n); // -1 none, 0 open beach, 1 half open, 2 big breakers (only where somebody wants them), 3 calm bay
    par((n + 3) / 4, [&](int q) { const int i = 4 * q; const double x = p[i].first, y = p[i].second, dx = D[i].first, dy = D[i].second; int k = 0;
      for (size_t z = 0; z + 3 < s.away.size(); z += 4) if (x >= s.away[z] && x <= s.away[z + 2] && y >= s.away[z + 1] && y <= s.away[z + 3]) k = -1; if (x > s.OX + SPAN - 6 || x < s.OX + 8 || s.lake_at(x - dx * 12, y - dy * 12)) k = -1;
      if (!k) { int free_ = 0; for (int a = 24; a < 400; a += 8) { if (s.land(x - dx * a, y - dy * a)) break; free_ = a; } if (free_ < 170) k = -1; }
      if (!k) { const double cx = x - dx * 120, cy = y - dy * 120; int c = 0; for (auto& v : DIR_) for (int a = 0; a < 3000; a += 48) if (s.land(cx + v[0] * a, cy + v[1] * a)) { ++c; break; } k = c <= 8 ? 0 : c <= 12 ? 1 : c <= 15 ? 3 : -1; }
      for (int z = i; z < min(n, i + 4); ++z) kind[z] = k; });
    for (int i = 0; i < n; ++i) { if (kind[i] < 0) { K[i] = -1; continue; } int c[4]{}; for (int j = i - 20; j <= i + 20; ++j) { const int k = kind[((j % n) + n) % n]; if (k >= 0) ++c[k]; } K[i] = c[0] >= c[1] && c[0] >= c[3] ? 0 : c[1] >= c[3] ? 1 : 3; }
    // the places somebody made: in still water nothing rolls in, at its soft edge only little washes; a place for waves says itself what rolls in. Never where no wave can be (kind -1)
    if (!s.zones.empty()) for (int i = 0; i < n; ++i) if (K[i] >= 0) { const double x = p[i].first - D[i].first * 20, y = p[i].second - D[i].second * 20; int k = K[i]; for (const Zone& z : s.zones) { if (z.kind == 1) continue; const double w = Sea::in(z, x, y); if (z.kind == 0) k = w > .6 ? -1 : w > .25 && k >= 0 ? 3 : k; else if (w >= .5 && z.c[1] >= 0) k = z.c[1] < .5 ? -1 : z.c[1] < 1.5 ? 3 : z.c[1] < 2.5 ? (K[i] == 3 ? 1 : K[i]) : 2; } K[i] = k; }
    int start = 0; for (int i = 0; i < n; ++i) if (K[i] < 0) { start = i; break; }
    for (int i = 0; i < n;) {
      const int a = (start + i) % n; if (K[a] < 0) { ++i; continue; } int j = i; while (j < n && K[(start + j) % n] == K[a]) ++j; vector<int> run; for (int q = i; q < j; ++q) run.push_back((start + q) % n); i = j; const double m = run.size() * STEP; if (m < 70) continue;
      const int parts = max(1, (int)ceil(m / 430)); const double size = run.size() / (double)parts;
      for (int q = 0; q < parts; ++q) {
        vector<int> R(run.begin() + (int)nearbyint(q * size), run.begin() + min((int)run.size(), (int)nearbyint((q + 1) * size))); if (R.size() > 16) R.pop_back(); vector<Point> P; double al = 0;
        for (size_t z = 0; z < R.size(); ++z) { if (z) al += hypot(p[R[z]].first - p[R[z - 1]].first, p[R[z]].second - p[R[z - 1]].second); P.push_back({p[R[z]].first, p[R[z]].second, D[R[z]].first, D[R[z]].second, al / 512, K[a] != 3 ? 78.0 : 66.0}); }
        for (int turn = 0; turn < 60; ++turn) { // where the shore bends in, the outer ends must not cross: shorter there, softly
          int bad = 0; for (size_t z = 0; z + 1 < P.size(); ++z) { Point &u = P[z], &v = P[z + 1]; const double ex = (v.x - v.dx * v.out) - (u.x - u.dx * u.out), ey = (v.y - v.dy * v.out) - (u.y - u.dy * u.out), tx = v.x - u.x, ty = v.y - u.y; if (ex * tx + ey * ty < .3 * (tx * tx + ty * ty)) u.out *= .93, v.out *= .93, ++bad; }
          vector<double> f(P.size()); for (int z = 0; z < (int)P.size(); ++z) { double b = 1e9; for (int g = -6; g <= 6; ++g) b = min(b, P[max(0, min((int)P.size() - 1, z + g))].out + abs(g) * 2.0); f[z] = b; } for (size_t z = 0; z < P.size(); ++z) P[z].out = f[z]; if (!bad) break; }
        vector<vector<Point>> cut(1); for (const Point& u : P) if (u.out >= 34) cut.back().push_back(u); else cut.emplace_back();
        for (auto& c : cut) { if (c.size() < 12) continue; const double z0 = c[0].along; for (Point& u : c) u.along -= z0; s.waves.push_back({K[a], thin(c)}); }
      }
    }
  }
}
struct Bit { int kind; Point p, q; double from, to; };
static bool inside(const Point& p, const Point& q, double x, double y, double& s, double& t) {
  s = .5; t = 0; const double e0 = p.dx * p.out, e1 = p.dy * p.out, f0 = q.dx * q.out, f1 = q.dy * q.out;
  for (int k = 0; k < 10; ++k) { const double gx = -(e0 + (f0 - e0) * s), gy = -(e1 + (f1 - e1) * s), rx = p.x + (q.x - p.x) * s + gx * t - x, ry = p.y + (q.y - p.y) * s + gy * t - y, j0 = (q.x - p.x) - (f0 - e0) * t, j1 = (q.y - p.y) - (f1 - e1) * t, D = j0 * gy - j1 * gx; if (fabs(D) < 1e-9) return false; const double ds = (rx * gy - ry * gx) / D, dt = (j0 * ry - j1 * rx) / D; s -= ds; t -= dt; if (fabs(ds) + fabs(dt) < 1e-5) break; if (fabs(s) > 9 || fabs(t) > 9) return false; }
  return s >= -1e-3 && s <= 1.001;
}
static int beach(const Sea& S, int n, const vector<Bit>& B, uint8_t* L) { // 256 x 256 dots of 2 m, BGRA
  const double DT = SQ / 256, x0 = S.OX + SQ * (n % 32), y1 = TOP - SQ * (n / 32); vector<double> best(65536, 1e9); int hits = 0; for (int i = 0; i < 65536; ++i) L[4 * i] = 0, L[4 * i + 1] = 128, L[4 * i + 2] = 0, L[4 * i + 3] = 128;
  for (const Bit& b : B) {
    const Point &p = b.p, &q = b.q; const double X[4] = {p.x + p.dx * 12, q.x + q.dx * 12, p.x - p.dx * p.out, q.x - q.dx * q.out}, Y[4] = {p.y + p.dy * 12, q.y + q.dy * 12, p.y - p.dy * p.out, q.y - q.dy * q.out}, u0 = *min_element(X, X + 4), u1 = *max_element(X, X + 4), v0 = *min_element(Y, Y + 4), v1 = *max_element(Y, Y + 4), seg = hypot(q.x - p.x, q.y - p.y);
    for (int j = max(0, (int)((y1 - v1) / 2) - 1); j <= min(255, (int)((y1 - v0) / 2) + 1); ++j) for (int i = max(0, (int)((u0 - x0) / 2) - 1); i <= min(255, (int)((u1 - x0) / 2) + 1); ++i) {
      double s, t; if (!inside(p, q, x0 + DT * (i + .5), y1 - DT * (j + .5), s, t)) continue; const double R = p.out + (q.out - p.out) * s, m = t * R; if (m < -12 || t > 1 || fabs(m) >= best[j * 256 + i]) continue;
      best[j * 256 + i] = fabs(m); ++hits; double lat = fmod(p.along + (q.along - p.along) * s, 2.0); if (lat < 0) lat += 2; if (lat > 1) lat = 2 - lat; const double far_ = max(0.0, m + 4.5); const int bl = b.kind < 3 ? 64 * b.kind + min(63, (int)nearbyint(1.04 * far_)) : 192 + 32 * (b.kind - 3) + min(31, (int)nearbyint(.52 * far_));
      const double e = min(b.from + seg * s, b.to + seg * (1 - s)), w = ss(-6, 6, m) * (1 - ss(.66, .90, t)) * ss(3.5, 16, e), dx = p.dx + (q.dx - p.dx) * s, dy = p.dy + (q.dy - p.dy) * s, z = hypot(dx, dy); uint8_t* o = L + 4 * (j * 256 + i); auto b8 = [](double v) { return (uint8_t)max(0.0, min(255.0, nearbyint(v))); };
      o[0] = (uint8_t)bl; o[1] = b8(127.5 - 127.5 * w * dx / (z ? z : 1)); o[2] = b8(255 * lat); o[3] = b8(127.5 + 127.5 * w * dy / (z ? z : 1));
    }
  }
  return hits;
}
#define API extern "C" __declspec(dllexport)
// the lakes above the sea: n rectangles of (west, south, east, north, how high the water stands), whole metres. A square of 4 m belongs to one when its middle lies in it; the higher water covers the lower
static void lift(Sea& s, int n, const double* b) {
  s.lat.clear(); s.lift.clear(); if (n > 0) s.lat.assign((size_t)(WA / 64) * (HA / 64), -1);
  for (int k = 0; k < n; ++k, b += 5) { const int i0 = max(0, (int)ceil((b[0] - WX - 2) / 4)), i1 = min(W4, (int)ceil((b[2] - WX - 2) / 4)), j0 = max(0, (int)ceil((b[1] - WY - 2) / 4)), j1 = min(H4, (int)ceil((b[3] - WY - 2) / 4)); const float z = (float)(b[4] - .3);
    for (int j = j0; j < j1; ++j) for (int i = i0; i < i1; ++i) { int32_t& f = s.lat[(size_t)(j >> 4) * (WA / 64) + (i >> 4)]; if (f < 0) f = (int32_t)(s.lift.size() / 256), s.lift.resize(s.lift.size() + 256); float& v = s.lift[256 * (size_t)f + 16 * (j & 15) + (i & 15)]; v = max(v, z); } }
}
// the land, the strokes on it (f: pairs of whole fields of 64 m from the window's corner) and the lakes. In a lake the land counts from its water on, so its shores, its shallows and its calm are worked out like those of the sea
API Sea* sea_new(int n, const int32_t* f, const float* add, double OX, int nl, const double* boxes) {
  Sea* s = new Sea; s->OX = OX;
  s->h.resize((size_t)W4 * H4); s->at.assign(WA / 64 * HA / 64, -1); s->add.assign(add, add + 4096 * (size_t)n); for (int k = 0; k < n; ++k) { if (f[2 * k] < 0 || f[2 * k + 1] < 0 || f[2 * k] >= WA / 64 || f[2 * k + 1] >= HA / 64) return nullptr; s->at[f[2 * k + 1] * (WA / 64) + f[2 * k]] = k; }
  fill(s->h.begin(), s->h.end(), FLAT);
  for (int k = 0; k < n; ++k) for (int v = 0; v < 16; ++v) for (int u = 0; u < 16; ++u) s->h[(size_t)(16 * f[2 * k + 1] + v) * W4 + 16 * f[2 * k] + u] += add[4096 * (size_t)k + 64 * (4 * v + 2) + 4 * u + 2];
  lift(*s, nl, boxes); if (!s->lat.empty()) for (int j = 0; j < H4; ++j) for (int i = 0; i < W4; i += 16) if (const int g = s->lat[(size_t)(j >> 4) * (WA / 64) + (i >> 4)]; g >= 0) for (int u = 0; u < 16; ++u) s->h[(size_t)j * W4 + i + u] -= s->lift[256 * (size_t)g + 16 * (j & 15) + u];
  // metres from the nearest land (exact, between the middles of the 4 m squares; 0 on land)
  vector<int32_t> q((size_t)W4 * H4); const int32_t none = 1 << 14; par(16, [&](int t) { const int a = W4 * t / 16, b = W4 * (t + 1) / 16; for (int j = 0; j < H4; ++j) for (int i = a; i < b; ++i) { const size_t k = (size_t)j * W4 + i; q[k] = s->h[k] > .3f ? 0 : j ? min(none, q[k - W4] + 1) : none; } for (int j = H4 - 2; j >= 0; --j) for (int i = a; i < b; ++i) { const size_t k = (size_t)j * W4 + i; q[k] = min(q[k], q[k + W4] + 1); } });
  s->d.resize(q.size()); par(H4, [&](int j) { const int32_t* g_ = &q[(size_t)j * W4]; vector<int> v(W4); vector<double> z(W4 + 1); int k = -1; auto cost = [&](int i) { return (double)g_[i] * g_[i] + (double)i * i; };
    for (int i = 0; i < W4; ++i) { if (g_[i] >= none) continue; double c = -1e18; while (k >= 0) { c = (cost(i) - cost(v[k])) / (2.0 * (i - v[k])); if (c <= z[k]) --k; else break; } if (k < 0) c = -1e18; v[++k] = i; z[k] = c; }
    int m = 0; for (int i = 0; i < W4; ++i) { if (k < 0) { s->d[(size_t)j * W4 + i] = 60000.f; continue; } while (m < k && z[m + 1] <= i) ++m; const double w = i - v[m], r = sqrt(w * w + (double)g_[v[m]] * g_[v[m]]); s->d[(size_t)j * W4 + i] = (float)(r == 0 ? 0 : 4 * r - 2); } });
  s->land16.resize((size_t)(W4 / 4) * (H4 / 4)); for (int j = 0; j < H4 / 4; ++j) for (int i = 0; i < W4 / 4; ++i) s->land16[(size_t)j * (W4 / 4) + i] = s->h[(size_t)(4 * j + 2) * W4 + 4 * i + 2] > .3f;
  lakes(*s); return s;
}
API void sea_free(Sea* s) { delete s; }
// other lakes on the same sea, for the running game: their water is calm at once, the shores stay those of the last build
API void sea_lakes(Sea* s, int n, const double* boxes) { lift(*s, n, boxes); s->live = true; }
// noise: 8,580 numbers; ramp: 4,001 x 6 (every 2 m from the shore); zones: n x 9; away: n x 4 (boxes without beach waves)
API void sea_set(Sea* s, const double* noise, const double* ramp, int calm, int lake, int nz, const double* z, int na, const double* away) { s->noise.assign(noise, noise + 8580); s->ramp.resize(4001); memcpy(s->ramp.data(), ramp, 4001 * sizeof(Two)); s->calm = calm != 0; s->lake = lake != 0; s->zones.resize(nz); memcpy(s->zones.data(), z, nz * sizeof(Zone)); s->away.assign(away, away + 4 * na); closed(*s); }
API double sea_dist(Sea* s, double x, double y) { return s->dist(x, y); }
API void sea_colour(Sea* s, double x, double y, double* o) { s->colour(x, y, o, o + 3); }
API void sea_strong(Sea* s, double x, double y, double* o) { strength(*s, x, y, o); }
API int sea_lake(Sea* s, double x, double y) { return s->lake_at(x, y); }
API int sea_inland(Sea* s, uint8_t* out) { if (s->inland.empty()) return 0; memcpy(out, s->inland.data(), s->inland.size()); return 1; }
// tiles of the colour (128 x 128 dots of 4 m): two pictures of 1,024 blocks each, one after the other
API void sea_fog(Sea* s, int n, const int32_t* t, uint8_t* out) { par(n, [&](int q) { const double DT = SQ / 128, x0 = s->OX + SQ * (t[q] % 32), top = TOP - SQ * (t[q] / 32); vector<double> c(128 * 128 * 6); for (int k = 0; k < 128; ++k) for (int i = 0; i < 128; ++i) s->colour(x0 + DT * (i + .5), top - DT * (k + .5), &c[6 * (128 * k + i)], &c[6 * (128 * k + i) + 3]); for (int p = 0; p < 2; ++p) for (int v = 0; v < 32; ++v) for (int u = 0; u < 32; ++u) { double px[16][3]; for (int e = 0; e < 16; ++e) memcpy(px[e], &c[6 * (128 * (4 * v + e / 4) + 4 * u + e % 4) + 3 * p], 24); bc6(px, out + 32768ll * q + 16384 * p + 16 * (32 * v + u)); } }); }
API void sea_fog_all(Sea* s, uint8_t* out) { par(264, [&](int v) { vector<double> c(4 * 512 * 6); for (int k = 0; k < 4; ++k) for (int i = 0; i < 512; ++i) s->colour(s->OX + (i + .5) * SQ / 16, TOP - (4 * v + k + .5) * SQ / 16, &c[6 * (512 * k + i)], &c[6 * (512 * k + i) + 3]); for (int p = 0; p < 2; ++p) for (int u = 0; u < 128; ++u) { double px[16][3]; for (int e = 0; e < 16; ++e) memcpy(px[e], &c[6 * (512 * (e / 4) + 4 * u + e % 4) + 3 * p], 24); bc6(px, out + 540672ll * p + 16 * (128 * v + u)); } }); }
static uint16_t code(double z) { return (uint16_t)max(0.0, min(65535.0, nearbyint(z * 40) + 32768)); }
// tiles of the depth (512 x 512 dots of 1 m) -> how high the highest dot of each
API void sea_deep(Sea* s, int n, const int32_t* t, uint16_t* out, float* high) { par(n, [&](int q) { const double DT = SQ / 512, x0 = s->OX + SQ * (t[q] % 32), top = TOP - SQ * (t[q] / 32); const bool rim = t[q] % 32 == 0 || t[q] % 32 == 31; double h = -1e9; for (int j = 0; j < 512; ++j) for (int i = 0; i < 512; ++i) { double z = s->ground((int)floor(x0 + DT * (i + .5)), (int)floor(top - DT * (j + .5))); if (rim) z = s->deep(x0 + DT * i, z); h = max(h, z); out[262144ll * q + 512 * j + i] = code(z); } high[q] = (float)h; }); }
API void sea_deep_all(Sea* s, uint16_t* out) { par(2112, [&](int j) { for (int i = 0; i < 1024; ++i) { const double x = s->OX + (i + .5) * SQ / 32; out[1024 * j + i] = code(s->deep(x, s->ground((int)floor(x), (int)floor(TOP - (j + .5) * SQ / 32)))); } }); }
API void sea_strength(Sea* s, uint8_t* out) { par(528, [&](int j) { for (int i = 0; i < 256; ++i) { double c[16][3]; for (int e = 0; e < 16; ++e) strength(*s, s->OX + (4 * i + e % 4 + .5) * SQ / 32, TOP - (4 * j + e / 4 + .5) * SQ / 32, c[e]); bc1(c, out + 8 * (256 * j + i)); } }); }
// how high the water stands at each place: the game's own picture of it (512 x 1056 dots over all squares, 0 .. 65535 for -800 .. 800 m). By it the game knows how deep a lake is: without it a lake up on the land has no ripples, and it is dark under its water.
// As in the game's picture a dot belongs to the lake that touches it, also when the lake begins half a dot beside it; where the sea is in the same dot, the one that covers more of it counts
API void sea_level(Sea* s, uint16_t* out) {
  const double DT = SPAN / 512, M = DT / 2; par(1056, [&](int j) { for (int i = 0; i < 512; ++i) {
    out[512 * j + i] = 32779; if (s->lat.empty()) continue; const double x0 = s->OX + DT * i - WX, y0 = TOP - DT * (j + 1) - WY; bool any = false; // metres from the window's corner
    for (int v = max(0, (int)floor((y0 - M) / 64)); v <= min(HA / 64 - 1, (int)floor((y0 + DT + M) / 64)) && !any; ++v) for (int u = max(0, (int)floor((x0 - M) / 64)); u <= min(WA / 64 - 1, (int)floor((x0 + DT + M) / 64)); ++u) any |= s->lat[(size_t)v * (WA / 64) + u] >= 0;
    if (!any) continue; vector<pair<float, int>> in; int sea = 0; float beside = 0; double least = 1e18;
    for (int v = max(0, (int)floor((y0 - M) / 4)); v < min(H4, (int)ceil((y0 + DT + M) / 4)); ++v) for (int u = max(0, (int)floor((x0 - M) / 4)); u < min(W4, (int)ceil((x0 + DT + M) / 4)); ++u) {
      const double x = 4 * u + 2, y = 4 * v + 2, a = max(max(x0 - x, x - x0 - DT), 0.0), b = max(max(y0 - y, y - y0 - DT), 0.0); const int f = s->lat[(size_t)(v >> 4) * (WA / 64) + (u >> 4)]; const float up = f < 0 ? 0 : s->lift[256 * (size_t)f + 16 * (v & 15) + (u & 15)];
      if (a > 0 || b > 0) { if (up > 0 && a * a + b * b < least) least = a * a + b * b, beside = up; continue; } if (up <= 0) { sea += s->h[(size_t)v * W4 + u] <= .3f; continue; } size_t k = 0; while (k < in.size() && in[k].first != up) ++k; if (k == in.size()) in.push_back({up, 0}); ++in[k].second; }
    float up = sea ? 0 : beside; int most = sea; for (const auto& [z, n] : in) if (n > most || (n == most && z > up)) most = n, up = z; if (up > 0) out[512 * j + i] = (uint16_t)nearbyint((up + .3 + 800) / 1600 * 65535); } });
}
// the beach waves -> how many; then sizes and points can be asked for
API int sea_waves(Sea* s) { plan(*s); return (int)s->waves.size(); }
API int sea_wave(Sea* s, int i, int* kind, double* p) { const Wave& w = s->waves[i]; *kind = w.kind; if (p) memcpy(p, w.p.data(), w.p.size() * sizeof(Point)); return (int)w.p.size(); }
// their pictures: t gets the numbers of the squares, L their dots (room for `room` of them) -> how many squares have waves; far_: the overview, 256 x 528 blocks
API int sea_beach(Sea* s, int room, int32_t* t, uint8_t* L, uint8_t* far_) {
  vector<vector<Bit>> S(32 * 66); for (const Wave& w : s->waves) { vector<double> c{0}; for (size_t i = 0; i + 1 < w.p.size(); ++i) c.push_back(c.back() + hypot(w.p[i + 1].x - w.p[i].x, w.p[i + 1].y - w.p[i].y));
    for (size_t i = 0; i + 1 < w.p.size(); ++i) { double u0 = 1e9, u1 = -1e9, v0 = 1e9, v1 = -1e9; for (const Point* z : {&w.p[i], &w.p[i + 1]}) for (const double g : {12.0, -z->out}) u0 = min(u0, z->x + z->dx * g), u1 = max(u1, z->x + z->dx * g), v0 = min(v0, z->y + z->dy * g), v1 = max(v1, z->y + z->dy * g);
      for (int a = (int)floor((u0 - s->OX) / SQ); a <= (int)floor((u1 - s->OX) / SQ); ++a) for (int b = (int)floor((TOP - v1) / SQ); b <= (int)floor((TOP - v0) / SQ); ++b) if (a >= 0 && a < 32 && b >= 0 && b < 66) S[b * 32 + a].push_back({w.kind, w.p[i], w.p[i + 1], c[i], c.back() - c[i + 1]}); } }
  vector<int> N; for (int n = 0; n < 32 * 66; ++n) if (!S[n].empty()) N.push_back(n); vector<vector<uint8_t>> P(N.size()); par((int)N.size(), [&](int i) { vector<uint8_t> l(262144); if (beach(*s, N[i], S[N[i]], l.data())) P[i] = move(l); });
  static const uint8_t E[16] = {0x20, 0, 0, 0xf0, 7, 0, 0, 2, 0xac, 0xaa, 0xaa, 0xaa, 0, 0, 0, 0}; for (int i = 0; i < 256 * 528; ++i) memcpy(far_ + 16 * i, E, 16); int k = 0;
  for (size_t i = 0; i < N.size(); ++i) { if (P[i].empty()) continue; if (k == room) return -1; t[k] = N[i]; memcpy(L + 262144ll * k, P[i].data(), 262144); ++k;
    for (int v = 0; v < 8; ++v) for (int u = 0; u < 8; ++u) { int D[16][4]; bool full = false; for (int e = 0; e < 16; ++e) { const uint8_t* o = &P[i][4 * ((8 * (4 * v + e / 4) + 4) * 256 + 8 * (4 * u + e % 4) + 4)]; D[e][0] = o[2]; D[e][1] = o[1]; D[e][2] = o[0]; D[e][3] = o[3]; full |= o[2] || o[1] != 128 || o[0] || o[3] != 128; } if (full) bc7(D, far_ + 16 * ((8 * (N[i] / 32) + v) * 256 + 8 * (N[i] % 32) + u)); } }
  return k;
}
