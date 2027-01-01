// bc1.cpp <in.raw> <out.bc1> <colour|plain>: a picture of 1024 x 1024 dots in blocks of 4 x 4, two colours and two between them for each (BC1), in nine sizes from 1024 down to 4. colour: its smaller sizes are averaged as light
#define _CRT_SECURE_NO_WARNINGS
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <vector>
using namespace std;
using P3 = array<float, 3>; struct Pic { int n; vector<P3> v; };
static float lin(float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }
static float srgb(float v) { v = clamp(v, 0.f, 1.f); return v <= .0031308f ? 12.92f * v : 1.055f * powf(v, 1 / 2.4f) - .055f; }
static uint16_t small_(const P3& c) { const auto q = [](float v, int m) { return static_cast<int>(clamp(v / 255 * m + .5f, 0.f, static_cast<float>(m))); }; return static_cast<uint16_t>(q(c[0], 31) << 11 | q(c[1], 63) << 5 | q(c[2], 31)); }
static P3 large(uint16_t c) { const int r = c >> 11, g = c >> 5 & 63, b = c & 31; return {static_cast<float>(r << 3 | r >> 2), static_cast<float>(g << 2 | g >> 4), static_cast<float>(b << 3 | b >> 2)}; }
static float K[3] = {.30f, .59f, .11f};
static float score(const P3* c, uint16_t a, uint16_t b, uint32_t& bits) // how far the 16 dots are from the four colours of these two, and which of them each dot takes
{
    const P3 p = large(a), q = large(b); P3 l[4] = {p, q, {}, {}}; for (int k = 0; k < 3; ++k) l[2][static_cast<size_t>(k)] = (2 * p[static_cast<size_t>(k)] + q[static_cast<size_t>(k)]) / 3, l[3][static_cast<size_t>(k)] = (p[static_cast<size_t>(k)] + 2 * q[static_cast<size_t>(k)]) / 3;
    float all = 0; bits = 0; for (int i = 0; i < 16; ++i) { float best = 1e30f; int at = 0; for (int e = 0; e < 4; ++e) { float d = 0; for (size_t k = 0; k < 3; ++k) { const float t = c[i][k] - l[e][k]; d += K[k] * t * t; } if (d < best) best = d, at = e; } all += best; bits |= static_cast<uint32_t>(at) << 2 * i; } return all;
}
static uint64_t block(const P3* c)
{
    P3 m{}; for (int i = 0; i < 16; ++i) for (size_t k = 0; k < 3; ++k) m[k] += c[i][k] / 16; float C[3][3]{}; for (int i = 0; i < 16; ++i) for (size_t a = 0; a < 3; ++a) for (size_t b = 0; b < 3; ++b) C[a][b] += (c[i][a] - m[a]) * (c[i][b] - m[b]) * sqrtf(K[a] * K[b]);
    P3 d{.6f, .7f, .4f}; for (int t = 0; t < 12; ++t) { P3 q{}; for (size_t a = 0; a < 3; ++a) for (size_t b = 0; b < 3; ++b) q[a] += C[a][b] * d[b]; const float l = sqrtf(q[0] * q[0] + q[1] * q[1] + q[2] * q[2]); if (l < 1e-9f) break; for (size_t a = 0; a < 3; ++a) d[a] = q[a] / l; }
    float lo = 1e9f, hi = -1e9f; for (int i = 0; i < 16; ++i) { float t = 0; for (size_t k = 0; k < 3; ++k) t += (c[i][k] - m[k]) * sqrtf(K[k]) * d[k]; lo = min(lo, t); hi = max(hi, t); } const float in = (hi - lo) / 32; lo += in; hi -= in;
    P3 a, b; for (size_t k = 0; k < 3; ++k) a[k] = m[k] + d[k] / sqrtf(K[k]) * hi, b[k] = m[k] + d[k] / sqrtf(K[k]) * lo; uint16_t e0 = 0, e1 = 0; uint32_t bits = 0; float best = 1e30f;
    for (int t = 0; t < 5; ++t) { const uint16_t x = small_(a), y = small_(b); uint32_t w; const float s = score(c, x, y, w); if (s < best) best = s, e0 = x, e1 = y, bits = w; else if (t) break; // the two colours that fit best to what the dots have taken
        float aa = 0, ab = 0, bb = 0; P3 ax{}, bx{}; for (int i = 0; i < 16; ++i) { constexpr float part[4] = {1, 0, 2 / 3.f, 1 / 3.f}; const float p = part[w >> 2 * i & 3], q = 1 - p; aa += p * p; ab += p * q; bb += q * q; for (size_t k = 0; k < 3; ++k) ax[k] += p * c[i][k], bx[k] += q * c[i][k]; } const float g = aa * bb - ab * ab; if (fabsf(g) < 1e-6f) break; for (size_t k = 0; k < 3; ++k) a[k] = (ax[k] * bb - bx[k] * ab) / g, b[k] = (bx[k] * aa - ax[k] * ab) / g; }
    for (int t = 0; t < 2; ++t) for (int s = 0; s < 6; ++s) for (const int by : {-1, 1}) { const int at[3] = {11, 5, 0}, most[3] = {31, 63, 31}, k = s % 3; uint16_t x = e0, y = e1; uint16_t& z = s < 3 ? x : y; const int v = (z >> at[k] & most[k]) + by; if (v < 0 || v > most[k]) continue; z = static_cast<uint16_t>((z & ~(most[k] << at[k])) | v << at[k]); uint32_t w; const float q = score(c, x, y, w); if (q < best) best = q, e0 = x, e1 = y, bits = w; }
    if (e0 < e1) { swap(e0, e1); bits ^= 0x55555555u; } else if (e0 == e1) bits = 0; // the larger one first, or the block would have three colours and black
    return static_cast<uint64_t>(bits) << 32 | static_cast<uint64_t>(e1) << 16 | e0;
}
int main(int n, char** v)
{
    if (n < 4) return 2; const bool colour = !strcmp(v[3], "colour"); if (!colour) K[0] = K[1] = .45f, K[2] = .10f; FILE* f = fopen(v[1], "rb"); int s[2]; if (!f || fread(s, 4, 2, f) != 2 || s[0] != 1024 || s[1] != 1024) return 1; vector<uint8_t> b(size_t(1024) * 1024 * 4); if (fread(b.data(), 1, b.size(), f) != b.size()) return 1; fclose(f);
    Pic p{1024, vector<P3>(size_t(1024) * 1024)}; for (size_t i = 0; i < p.v.size(); ++i) for (size_t k = 0; k < 3; ++k) { const float t = b[4 * i + k] / 255.f; p.v[i][k] = colour ? lin(t) : t; }
    f = fopen(v[2], "wb"); if (!f) return 1; double off = 0; for (int l = 0; l < 9; ++l) { const int m = p.n / 4; vector<uint64_t> o(size_t(m) * m); vector<thread> t; vector<double> e(8); for (int w = 0; w < 8; ++w) t.emplace_back([&, w] { for (int y = m * w / 8; y < m * (w + 1) / 8; ++y) for (int x = 0; x < m; ++x) { P3 c[16]; for (int i = 0; i < 16; ++i) for (size_t k = 0; k < 3; ++k) { const float q = p.v[size_t(4 * y + i / 4) * p.n + 4 * x + i % 4][k]; c[i][k] = 255 * (colour ? srgb(q) : q); }
                const uint64_t r = o[size_t(y) * m + x] = block(c); uint32_t bits; e[w] += score(c, static_cast<uint16_t>(r), static_cast<uint16_t>(r >> 16), bits); } }); for (thread& q : t) q.join(); if (!l) { for (const double q : e) off += q; } fwrite(o.data(), 8, o.size(), f);
        Pic q{p.n / 2, vector<P3>(size_t(p.n / 2) * (p.n / 2))}; for (int y = 0; y < q.n; ++y) for (int x = 0; x < q.n; ++x) for (size_t k = 0; k < 3; ++k) q.v[size_t(y) * q.n + x][k] = (p.v[size_t(2 * y) * p.n + 2 * x][k] + p.v[size_t(2 * y) * p.n + 2 * x + 1][k] + p.v[size_t(2 * y + 1) * p.n + 2 * x][k] + p.v[size_t(2 * y + 1) * p.n + 2 * x + 1][k]) / 4; p = move(q); }
    fclose(f); printf("%s: a dot is %.1f of 255 off\n", v[2], sqrt(off / (1024. * 1024)));
}
