// cobble.cpp <folder> <look>: our own cobblestone, made out of numbers only: no photo and no picture of a game is in it.
// Long, rounded stones lie in rows across the road. Every stone has its own width, outline, dome, tilt, height, colour and pits; between them lies dark earth with grit.
// The picture is 3 m wide and high and goes on without a seam in both directions. Every row of stones ends on a straight joint, so a road may go on at any row, moved across by any distance.
// Writes <look>-clean, <look>-dirty (colours), <look>-heights (green: how rough, blue: how high) and <look>-bumps, each as raw dots: two whole numbers (wide, high), then red green blue alpha
#define _CRT_SECURE_NO_WARNINGS
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>
using namespace std;
constexpr int N = 1024, SS = 2, M = N * SS; constexpr float kSize = 3.f, kFirst = .017f; // dots of the picture; how many looks a dot gets each way; metres; where the first joint between two rows lies (in the picture's own height), as looks.inl has it
struct C3 { float r, g, b; };
static float sat(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static float ease(float a, float b, float v) { v = sat((v - a) / (b - a)); return v * v * (3 - 2 * v); }
static float mixf(float a, float b, float t) { return a + (b - a) * t; }
static C3 mixc(C3 a, C3 b, float t) { return {mixf(a.r, b.r, t), mixf(a.g, b.g, t), mixf(a.b, b.b, t)}; }
static float lin(float v) { return v <= .04045f ? v / 12.92f : powf((v + .055f) / 1.055f, 2.4f); }
static float srgb(float v) { v = sat(v); return v <= .0031308f ? 12.92f * v : 1.055f * powf(v, 1 / 2.4f) - .055f; }
static C3 tone(int r, int g, int b) { return {lin(r / 255.f), lin(g / 255.f), lin(b / 255.f)}; }
static uint32_t lot(int i, int j, uint32_t s) { uint32_t h = uint32_t(i) * 374761393u + uint32_t(j) * 668265263u + s * 2246822519u + 77u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; return h ^ h >> 15; }
static float luck(int i, int j, uint32_t s) { return float(lot(i, j, s) >> 8) / 16777216.f; }
static int wrap(int i, int n) { i %= n; return i < 0 ? i + n : i; }
static float hills(float x, float y, int c, uint32_t s) // soft hills and hollows, c of them across the picture, without a seam. -1 to 1
{
    const float u = x * c, v = y * c; const int i = int(floorf(u)), j = int(floorf(v)); const float a = u - i, b = v - j, p = a * a * a * (a * (a * 6 - 15) + 10), q = b * b * b * (b * (b * 6 - 15) + 10);
    const auto g = [&](int di, int dj) { const float t = luck(wrap(i + di, c), wrap(j + dj, c), s) * 6.2831853f; return cosf(t) * (a - di) + sinf(t) * (b - dj); };
    return 1.42f * mixf(mixf(g(0, 0), g(1, 0), p), mixf(g(0, 1), g(1, 1), p), q);
}
static float rough(float x, float y, int c, int times, uint32_t s) { float o = 0, k = .5f; for (int t = 0; t < times; ++t, c *= 2, k *= .5f) o += k * hills(x, y, c, s + t * 101u); return o; }
struct Near { float first, second; uint32_t who; };
static Near dots(float x, float y, int c, uint32_t s) // how far the two nearest of many scattered dots are, in their own distance
{
    const float u = x * c, v = y * c; const int i = int(floorf(u)), j = int(floorf(v)); Near o{9, 9, 0};
    for (int dj = -1; dj < 2; ++dj) for (int di = -1; di < 2; ++di) { const int a = wrap(i + di, c), b = wrap(j + dj, c); const float d = hypotf(i + di + luck(a, b, s) - u, j + dj + luck(a, b, s + 1) - v); if (d < o.first) o = {d, o.first, lot(a, b, s + 2)}; else o.second = min(o.second, d); }
    return o;
}
struct Look { const char* name; int rows; float wide, uneven, joint, edge, lift, dome, high; vector<pair<float, C3>> tones; C3 earth, moss, dust; float mossy, rim, bright, differ = 1, dents = 0, steps = 1; };
struct Stone { float at, a, b, cx, turn, skew, corner, up, tx, ty, wear, pits, light, rust; C3 one, two; };
struct Dot { float h = 0, rough_ = 0; C3 clean{}, dirty{}; };
int main(int n, char** v)
{
    if (n < 3) return 2; const string to = v[1], want = v[2];
    const vector<pair<float, C3>> old_ = {{.36f, tone(86, 93, 99)}, {.24f, tone(76, 77, 78)}, {.22f, tone(104, 96, 88)}, {.05f, tone(106, 88, 76)}, {.13f, tone(108, 110, 110)}}, pale = {{.30f, tone(142, 143, 142)}, {.30f, tone(128, 124, 118)}, {.18f, tone(150, 142, 130)}, {.12f, tone(116, 120, 124)}, {.10f, tone(136, 118, 102)}};
    const vector<pair<float, C3>> even = {{.46f, tone(80, 86, 91)}, {.30f, tone(76, 79, 81)}, {.24f, tone(86, 82, 77)}}; // nearly the same slate for all of them, a few a little browner
    const vector<Look> all = {{"rows", 17, .265f, .36f, .0056f, .034f, .017f, .0085f, 1, old_, tone(40, 34, 29), tone(66, 78, 36), tone(120, 106, 88), .10f, .55f, 1},
                              {"mossy", 17, .265f, .36f, .0068f, .034f, .017f, .0085f, 1, pale, tone(62, 54, 44), tone(74, 92, 40), tone(136, 122, 102), .75f, .35f, 1},
                              {"small", 34, .118f, .28f, .0046f, .030f, .013f, .0095f, 1, old_, tone(44, 38, 32), tone(66, 78, 36), tone(120, 106, 88), .15f, .45f, 1},
                              {"calm", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(33, 29, 25), tone(56, 66, 32), tone(92, 82, 70), .10f, .60f, .92f, .34f},
                              {"dents", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(30, 27, 23), tone(52, 61, 30), tone(86, 77, 66), .10f, .75f, .90f, .34f, .85f},
                              {"rough", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(26, 23, 20), tone(46, 55, 27), tone(78, 69, 59), .10f, .85f, .80f, .34f, 1.f},
                              {"uneven", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(27, 24, 21), tone(47, 56, 27), tone(79, 70, 60), .10f, .75f, .70f, .34f, .42f, 2.4f},
                              {"quiet", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(28, 25, 22), tone(48, 57, 28), tone(80, 71, 61), .10f, .70f, .66f, .34f, .20f, 2.4f},
                              {"dark", 17, .265f, .20f, .0056f, .034f, .017f, .0085f, 1, even, tone(28, 25, 22), tone(48, 57, 28), tone(80, 71, 61), .10f, .60f, .62f, .30f}};
    const Look* L = nullptr; for (const Look& l : all) if (want == l.name) L = &l; if (!L) { puts("rows, mossy, small, calm, dark, dents, rough, uneven or quiet"); return 2; }
    const float deep = kSize / L->rows; vector<vector<Stone>> R(size_t(L->rows));
    for (int r = 0; r < L->rows; ++r) { // the stones of a row: as many as fit, each a little wider or narrower, and none may have its joint where the row before has one
        const int many = int(kSize / L->wide + .5f); vector<float> e; for (uint32_t t = 0; t < 60; ++t) { vector<float> q; float sum = 0; for (int k = 0; k < many; ++k) { const float w = mixf(1 - L->uneven, 1 + L->uneven * 1.25f, luck(r, k, 11 + 97 * t)); q.push_back(sum); sum += w; } const float by = luck(r, 99, 12 + 97 * t); for (float& x : q) x = fmodf(x / sum + by, 1.f); sort(q.begin(), q.end());
            bool good = true; const auto far_ = [&](const vector<float>& o) { for (const float a : o) for (const float b : q) { float d = fabsf(a - b); d = min(d, 1 - d) * kSize; if (d < .16f * L->wide) good = false; } }; if (r) { vector<float> o; for (const Stone& s : R[size_t(r) - 1]) o.push_back(s.at); far_(o); } if (r == L->rows - 1) { vector<float> o; for (const Stone& s : R[0]) o.push_back(s.at); far_(o); } if (t == 0 || good) e = q; if (good) break; }
        for (size_t k = 0; k < e.size(); ++k) { const int i = r * 100 + int(k); const auto u = [&](uint32_t q) { return luck(i, 5, 400 + q); }; Stone s; s.at = e[k]; const float w = (k + 1 < e.size() ? e[k + 1] : e[0] + 1) - e[k]; s.cx = (e[k] + w / 2) * kSize; s.a = w * kSize / 2 - L->joint * mixf(.7f, 1.5f, u(0)); s.turn = (u(1) - .5f) * .085f; s.b = deep / 2 - L->joint * mixf(.65f, 1.35f, u(2)) - fabsf(s.turn) * s.a * .45f; s.skew = (u(3) - .5f) * .22f; s.corner = .61f + (u(4) - .5f) * .38f * mixf(.5f, 1, L->differ); s.up = (u(5) - .5f) * .008f * L->steps; s.tx = (u(6) - .5f) * .055f * mixf(1, L->steps, .75f); s.ty = (u(7) - .5f) * .075f * mixf(1, L->steps, .75f); if (L->steps > 1) s.up = max(s.up, fabsf(s.tx) * s.a + fabsf(s.ty) * s.b - .009f); /* however much it leans, its lowest edge stands out of the earth */ s.wear = mixf(.5f, u(8), mixf(.4f, 1, L->differ)); s.pits = mixf(.42f, ease(.25f, .95f, u(9)), mixf(.45f, 1, L->differ)); s.light = 1 + (u(10) - .5f) * .44f * L->differ; s.rust = mixf(.55f, u(11), mixf(.35f, 1, L->differ));
            const auto pick = [&](float p) { for (const auto& [q, c] : L->tones) { if (p < q) return c; p -= q; } return L->tones[0].second; }; s.one = pick(u(12)); s.two = pick(u(13)); R[size_t(r)].push_back(s); } }
    // soft spots of one size, close together as in old basalt: chance, with everything taken out that is much finer or much coarser
    const auto spots = [](float fine, float coarse, uint32_t seed) { vector<float> v(size_t(M) * M); for (int y = 0; y < M; ++y) for (int x = 0; x < M; ++x) v[size_t(y) * M + x] = luck(x, y, seed) - .5f;
        const auto soft_ = [](const vector<float>& in, float s) { const int r = int(ceilf(3 * s)); vector<float> k(size_t(2 * r + 1)), a(in.size()), b(in.size()); float all = 0; for (int i = -r; i <= r; ++i) all += k[size_t(i + r)] = expf(-.5f * i * i / (s * s)); for (float& q : k) q /= all; vector<thread> t; for (int w = 0; w < 8; ++w) t.emplace_back([&, w] { for (int y = M * w / 8; y < M * (w + 1) / 8; ++y) for (int x = 0; x < M; ++x) { float o = 0; for (int i = -r; i <= r; ++i) o += k[size_t(i + r)] * in[size_t(y) * M + (x + i & M - 1)]; a[size_t(y) * M + x] = o; } }); for (thread& q : t) q.join(); t.clear();
            for (int w = 0; w < 8; ++w) t.emplace_back([&, w] { for (int y = M * w / 8; y < M * (w + 1) / 8; ++y) for (int x = 0; x < M; ++x) { float o = 0; for (int i = -r; i <= r; ++i) o += k[size_t(i + r)] * a[size_t(y + i & M - 1) * M + x]; b[size_t(y) * M + x] = o; } }); for (thread& q : t) q.join(); return b; };
        const vector<float> a = soft_(v, fine), b = soft_(v, coarse); double sum = 0; for (size_t i = 0; i < v.size(); ++i) { v[i] = a[i] - b[i]; sum += v[i] * v[i]; } const float one = float(1 / sqrt(sum / v.size())); for (float& q : v) q *= one; return v; };
    const vector<float> big = spots(2.5f, 4.4f, 811), small_ = spots(1.35f, 2.4f, 812);
    vector<Dot> D(size_t(M) * M);
    const auto look = [&](int X, int Y) { Dot o; const float x = (X + .5f) / M, y = (Y + .5f) / M; float along = y - kFirst; along -= floorf(along); const int r = min(L->rows - 1, int(along * L->rows)); const vector<Stone>& Q = R[size_t(r)]; const Stone* s = &Q.back(); float ax = x * kSize; for (size_t k = 0; k < Q.size(); ++k) { const float e = k + 1 < Q.size() ? Q[k + 1].at : Q[0].at + 1; if (x >= Q[k].at && x < e) { s = &Q[k]; break; } if (k + 1 == Q.size()) { s = &Q[k]; if (x < Q[0].at) ax += kSize; } }
        float px = ax - s->cx, py = (along * L->rows - r - .5f) * deep; { const float c = cosf(s->turn), q = sinf(s->turn), a = px * c + py * q, b = py * c - px * q; px = a; py = b; } px += .0075f * hills(x, y, 34, 21) + .003f * hills(x, y, 96, 22); py += .0050f * hills(x, y, 30, 23) + .0022f * hills(x, y, 90, 24);
        const float a = s->a, b = s->b * (1 + s->skew * px / a), rc = min(a, b) * s->corner, qx = fabsf(px) - (a - rc), qy = fabsf(py) - (b - rc), d = -(hypotf(max(qx, 0.f), max(qy, 0.f)) + min(max(qx, qy), 0.f) - rc);
        const float e = d <= 0 ? 0 : d < L->edge ? sqrtf(1 - (1 - d / L->edge) * (1 - d / L->edge)) : 1, dome = max(0.f, 1 - px * px / (a * a)) * max(0.f, 1 - py * py / (b * b));
        const float soft = hills(x, y, 52, 31) * .6f + hills(x, y, 110, 32) * .4f, fine = rough(x, y, 230, 2, 33); const size_t at = size_t(Y) * M + X; const float two = ease(-.20f, .30f, hills(x, y, 38, 56)), n0 = big[at], n1 = small_[at], w = mixf(n0 + .35f * n1, n1 + .30f * n0, two), some = mixf(.28f, 1, ease(-.72f, .05f, hills(x, y, 28, 54) + .45f * hills(x, y, 74, 57) + (s->pits - .5f) * .6f)), old_ = L->dents * ease(.002f, .020f, d) * some, hole = old_ * ease(-.15f, 1.15f, w), ridge = old_ * ease(-.05f, -1.1f, w); // dents of two sizes, close together: what stands between them is worn pale
        const float mask = ease(-.45f, .65f, hills(x, y, 40, 45) + (s->pits - .5f) * 1.5f), dent = .62f * hills(x, y, 128, 41) + .46f * hills(x + .013f * hills(x, y, 150, 42), y, 236, 43) + .20f * hills(x, y, 400, 44), pit = mask * ease(.10f, .46f, dent);
        const Near g = dots(x, y, 330, 51); const float grit = ease(.52f, .1f, g.first) * ((g.who & 255) < 170), earth = .0016f * rough(x, y, 60, 3, 52) + .0030f * grit, moss_ = ease(.15f, .55f, .5f * hills(x, y, 9, 61) + .5f * hills(x, y, 24, 62) + L->mossy - .35f), tuft = .5f + .5f * rough(x, y, 190, 2, 63);
        const float top = s->up + L->lift * e + L->dome * dome + s->tx * px + s->ty * py + (.0014f * soft + .0007f * fine - .0026f * pit - .0036f * hole + .0006f * ridge) * e, low = earth + .0035f * moss_ * tuft; const float in = ease(-.0008f, .0022f, d); o.h = mixf(low, max(low, top), in);
        // colours: the stone's own two tones in clouds, brown rims, paler where feet and wheels polish it, dark pits, light grains
        const float cloud = ease(-.45f, .45f, .7f * hills(x, y, 46, 71) + .5f * hills(x, y, 120, 72) + (s->wear - .5f) * .5f), rim = L->rim * s->rust * ease(.030f, .004f, d) * ease(-.6f, .4f, hills(x, y, 60, 73)); C3 c = mixc(s->one, s->two, .55f * cloud); c = mixc(c, tone(104, 82, 64), rim);
        const Near sp = dots(x, y, 420, 74); const float grain = ((sp.who & 255) < 50) * ease(.36f, .08f, sp.first), k = s->light * (1 + .20f * soft + .24f * fine) * (1 - .42f * pit) * (1 - .74f * hole) * (1 + .50f * ridge) * (1 + .20f * dome * s->wear + .10f * e) * (1 + (L->dents > 0 ? .22f : .55f) * grain) * mixf(.62f, 1, ease(0, .016f, d)); c = {c.r * k, c.g * k, c.b * k};
        const float ek = 1 + .5f * rough(x, y, 80, 3, 75) + .75f * grit; C3 q{L->earth.r * ek, L->earth.g * ek, L->earth.b * ek}; const C3 m{L->moss.r * (.55f + .9f * tuft), L->moss.g * (.55f + .9f * tuft), L->moss.b * (.55f + .9f * tuft)};
        o.clean = mixc(mixc(q, m, moss_ * .85f), c, in); const float over_ = ease(.013f, .002f, d) * ease(-.2f, .5f, hills(x, y, 70, 76)), more = ease(-.35f, .35f, .6f * hills(x, y, 11, 64) + .4f * hills(x, y, 40, 65) + .2f), dusty = .30f + .30f * ease(-.4f, .5f, hills(x, y, 26, 77)) + .25f * over_; o.dirty = mixc(mixc({L->dust.r * .72f * ek, L->dust.g * .72f * ek, L->dust.b * .72f * ek}, m, more * .75f), mixc(c, L->dust, dusty * .6f), in);
        o.rough_ = mixf(.96f, sat(.64f - .20f * dome * s->wear - .05f * e + .16f * pit + .22f * hole - .10f * ridge + .10f * fine), in); return o; };
    const int threads = 8; const auto each = [&](const auto& f) { vector<thread> t; for (int i = 0; i < threads; ++i) t.emplace_back([&, i] { for (int y = M * i / threads; y < M * (i + 1) / threads; ++y) f(y); }); for (thread& q : t) q.join(); };
    each([&](int y) { for (int x = 0; x < M; ++x) D[size_t(y) * M + x] = look(x, y); });
    vector<float> H(D.size()), B; for (size_t i = 0; i < D.size(); ++i) H[i] = D[i].h; const auto blur = [&](int r) { vector<float> a(H.size()), b(H.size()); each([&](int y) { float s = 0; for (int x = -r; x <= r; ++x) s += H[size_t(y) * M + wrap(x, M)]; for (int x = 0; x < M; ++x) { a[size_t(y) * M + x] = s / (2 * r + 1); s += H[size_t(y) * M + wrap(x + r + 1, M)] - H[size_t(y) * M + wrap(x - r, M)]; } });
        each([&](int x) { float s = 0; for (int y = -r; y <= r; ++y) s += a[size_t(wrap(y, M)) * M + x]; for (int y = 0; y < M; ++y) { b[size_t(y) * M + x] = s / (2 * r + 1); s += a[size_t(wrap(y + r + 1, M)) * M + x] - a[size_t(wrap(y - r, M)) * M + x]; } }); return b; };
    const vector<float> b1 = blur(int(.011f / kSize * M)), b2 = blur(int(.030f / kSize * M)); float lo = 1e9f, hi = -1e9f; for (const float h : H) lo = min(lo, h), hi = max(hi, h);
    vector<uint8_t> clean(size_t(N) * N * 4), dirty(clean), heights(clean), bumps(clean); const float dot_ = kSize / M;
    each([&](int Y) { if (Y % SS) return; const int y = Y / SS; for (int x = 0; x < N; ++x) { C3 a{}, b{}; float h = 0, ro = 0, nx = 0, ny = 0; for (int j = 0; j < SS; ++j) for (int i = 0; i < SS; ++i) { const int X = x * SS + i, Z = y * SS + j; const size_t k = size_t(Z) * M + X; const Dot& d = D[k]; const float shade = clamp(1 - .33f * max(0.f, b1[k] - H[k]) / .006f - .30f * max(0.f, b2[k] - H[k]) / .010f, .34f, 1.f);
                a = {a.r + d.clean.r * shade, a.g + d.clean.g * shade, a.b + d.clean.b * shade}; b = {b.r + d.dirty.r * shade, b.g + d.dirty.g * shade, b.b + d.dirty.b * shade}; h += d.h; ro += d.rough_; const float gx = (H[size_t(Z) * M + wrap(X + 1, M)] - H[size_t(Z) * M + wrap(X - 1, M)]) / (2 * dot_), gy = (H[size_t(wrap(Z + 1, M)) * M + X] - H[size_t(wrap(Z - 1, M)) * M + X]) / (2 * dot_), l = sqrtf(1 + gx * gx + gy * gy); nx -= gx / l; ny -= gy / l; }
            const float q = 1.f / (SS * SS); const size_t k = (size_t(y) * N + x) * 4; const auto put = [&](vector<uint8_t>& o, float r, float g, float bl) { o[k] = uint8_t(sat(r) * 255 + .5f); o[k + 1] = uint8_t(sat(g) * 255 + .5f); o[k + 2] = uint8_t(sat(bl) * 255 + .5f); o[k + 3] = 255; };
            put(clean, srgb(a.r * q * L->bright), srgb(a.g * q * L->bright), srgb(a.b * q * L->bright)); put(dirty, srgb(b.r * q * L->bright), srgb(b.g * q * L->bright), srgb(b.b * q * L->bright)); put(heights, 0, ro * q, mixf(.12f, .92f, (h * q - lo) / (hi - lo))); put(bumps, .5f + .5f * nx * q, .5f + .5f * ny * q, 1); } });
    const auto save = [&](const char* what, const vector<uint8_t>& o) { FILE* f = fopen((to + "/" + L->name + "-" + what + ".raw").c_str(), "wb"); if (!f) exit(1); const int s[2] = {N, N}; fwrite(s, 4, 2, f); fwrite(o.data(), 1, o.size(), f); fclose(f); };
    save("clean", clean); save("dirty", dirty); save("heights", heights); save("bumps", bumps); printf("%s: %d rows, heights %.1f to %.1f mm\n", L->name, L->rows, lo * 1000, hi * 1000);
}
