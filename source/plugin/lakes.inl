// lakes.inl: lakes that lie higher than the sea. The game keeps a list of flat waters, each a rectangle with a height of its own, and the sea is just the first of them. A lake of ours is a few rectangles more in that list:
// they reach a little into the shore, so the land hides their edges. One click fills a hollow, or digs one first where the land has none. The editor puts the rectangles into the running game; the builder writes the same ones
// into the map's file (platform\levels\americas\water), which the game reads when it starts.

// ---- the land round a place, every so many metres ----
struct Raster { int x0 = 0, y0 = 0, n = 0, step = 1; std::vector<float> z; float x(int k) const { return static_cast<float>(x0 + k % n * step); } float y(int k) const { return static_cast<float>(y0 + k / n * step); } float at(int k) const { return z[static_cast<size_t>(k)]; } bool edge(int k) const { const int i = k % n, j = k / n; return !i || !j || i == n - 1 || j == n - 1; }
    int near_(float px, float py) const { const auto c = [&](float v, int o) { return std::clamp(static_cast<int>(std::lround((v - static_cast<float>(o)) / static_cast<float>(step))), 0, n - 1); }; return c(py, y0) * n + c(px, x0); } };
template <class F> void round_about(const Raster& r, int k, F f) { const int i = k % r.n, j = k / r.n; for (int b = std::max(0, j - 1); b <= std::min(r.n - 1, j + 1); ++b) for (int a = std::max(0, i - 1); a <= std::min(r.n - 1, i + 1); ++a) if (a != i || b != j) f(b * r.n + a); }
Raster land_round(float x, float y, int half, int step)
{
    Raster r; r.step = step; r.n = 2 * (half / step) + 1; r.x0 = static_cast<int>(std::lround(x / static_cast<float>(step))) * step - half / step * step; r.y0 = static_cast<int>(std::lround(y / static_cast<float>(step))) * step - half / step * step; r.z.resize(static_cast<size_t>(r.n) * static_cast<size_t>(r.n)); Fresh f; size_t k = 0;
    for (int j = 0; j < r.n; ++j) for (int i = 0; i < r.n; ++i) { const int a = r.x0 + i * step, b = r.y0 + j * step; r.z[k++] = base_at(a, b) + f.both(a, b)[0]; } return r;
}
constexpr float kSeaTop = .3f, kLakeLeast = .8f, kLakeKeeps = .5f, kUnderRim = .25f; // how high the sea stands; so deep must a hollow be for a new lake, and so deep to keep one; the water stays so far below the lowest place of its rim
struct Hollow { bool found = false, wide = false; int look = 0; float bottom = 0, spill = 0, at[2]{}; }; // spill: at this height the water runs out. wide: it reaches farther than the land we looked at, so the true one is higher. look: how far we had to look, see kFit
Hollow pour(const Raster& r, int k, float least) // water poured out here runs down, over small pits, until it stays somewhere: how high can it stand there?
{
    Hollow o; std::vector<uint8_t> seen; std::vector<int> todo; const auto seen_ = [&](int q) -> uint8_t& { return seen[static_cast<size_t>(q)]; };
    for (int turn = 0; turn < 40; ++turn) {
        for (;;) { int low = k; round_about(r, k, [&](int q) { if (r.at(q) < r.at(low)) low = q; }); if (low == k) break; k = low; } // downhill
        const float bottom = r.at(k), floor_ = std::max(bottom, kSeaTop); seen.assign(r.z.size(), 0);
        if (bottom <= kSeaTop) { todo.assign(1, k); seen_(k) = 1; for (size_t i = 0; i < todo.size(); ++i) { const int c = todo[i]; if (r.edge(c)) { o.wide = true; o.spill = kSeaTop; return o; } round_about(r, c, [&](int e) { if (!seen_(e) && r.at(e) <= kSeaTop) seen_(e) = 1, todo.push_back(e); }); } seen.assign(r.z.size(), 0); } // so low that it is the sea, unless land closes it in all round
        using At = std::pair<float, int>; std::priority_queue<At, std::vector<At>, std::greater<At>> q; seen_(k) = 1; q.push({bottom, k}); float level = bottom; int out = -1; bool wide = false;
        while (!q.empty()) { const auto [z, c] = q.top(); q.pop(); if (z > level) level = z; if (z < bottom - .5f || (level > kSeaTop && z <= kSeaTop)) { out = c; break; } if (r.edge(c)) { wide = true; break; } round_about(r, c, [&](int e) { if (!seen_(e)) seen_(e) = 1, q.push({r.at(e), e}); }); } // it rises, and always flows on over the lowest place of its shore
        if (level - floor_ >= least || wide) { o.found = level - floor_ >= least; o.wide = wide; o.bottom = bottom; o.spill = level; o.at[0] = r.x(k); o.at[1] = r.y(k); return o; } if (out < 0) return o; k = out;
    } return o;
}
constexpr std::array<std::array<int, 3>, 4> kHollowLooks = {{{128, 1, 0}, {512, 4, 1}, {2048, 16, 3}, {6144, 48, 5}}};
Hollow hollow_step(float x, float y, size_t i) { const auto& l = kHollowLooks[i]; const Raster r = land_round(x, y, l[0], l[1]); Hollow o = pour(r, r.near_(x, y), kLakeLeast); o.look = l[2]; return o; }
Hollow hollow_at(float x, float y) // a quick look, coarser the farther it goes; lake_fit looks closely
{
    Hollow o; for (size_t i = 0; i < kHollowLooks.size(); ++i) { o = hollow_step(x, y, i); if (!o.wide) return o; } return o;
}

// ---- a lake's place ----
bool in_round(const std::array<int, 4>& b, float x, float y, float more) { return x >= static_cast<float>(b[0]) - more && y >= static_cast<float>(b[1]) - more && x <= static_cast<float>(b[2]) + more && y <= static_cast<float>(b[3]) + more; }
bool in_boxes(const Lake& w, float x, float y) { return (w.all[2] < w.all[0] || in_round(w.all, x, y, 0)) && std::any_of(w.l.begin(), w.l.end(), [&](const std::array<int, 4>& b) { return x >= static_cast<float>(b[0]) && y >= static_cast<float>(b[1]) && x <= static_cast<float>(b[2]) && y <= static_cast<float>(b[3]); }); }
double boxes_area(const Lake& w) { double o = 0; for (const auto& b : w.l) o += static_cast<double>(b[2] - b[0]) * (b[3] - b[1]); return o; }
std::array<int, 4> whole_box(const Lake& w) { std::array<int, 4> o{INT_MAX, INT_MAX, INT_MIN, INT_MIN}; for (const auto& e : w.l) { o[0] = std::min(o[0], e[0]); o[1] = std::min(o[1], e[1]); o[2] = std::max(o[2], e[2]); o[3] = std::max(o[3], e[3]); } return o; }
void lake_box(Lake& w) { w.all = whole_box(w); }
using ShoreLine = std::vector<std::array<float, 4>>; constexpr std::array<std::array<int, 2>, 6> kFit = {{{128, 1}, {256, 1}, {512, 2}, {1024, 4}, {2048, 8}, {4096, 16}}}; // so far to all sides, a point every so many metres
int look_of(const Lake& w) { if (w.l.empty()) return 0; const auto b = whole_box(w); const float e = std::max({w.at[0] - static_cast<float>(b[0]), static_cast<float>(b[2]) - w.at[0], w.at[1] - static_cast<float>(b[1]), static_cast<float>(b[3]) - w.at[1]}); int k = 0; while (k < 5 && static_cast<float>(kFit[static_cast<size_t>(k)][0]) < e * .9f) ++k; return k; } // a lake that is there already: about as far as it reached
bool lake_fit(Lake& w, ShoreLine* line = nullptr, int look = -1) // its rectangles, for the land as it is now. The water sinks when it would run out. false: no water stays here any more
{
    const int first = look < 0 ? look_of(w) : look; for (int turn = first; turn < 6; ++turn) {
        const auto& s = kFit[static_cast<size_t>(turn)]; const Raster r = land_round(w.at[0], w.at[1], s[0], s[1]); const Hollow h = pour(r, r.near_(w.at[0], w.at[1]), kLakeKeeps); if (h.wide && w.level > h.spill - kUnderRim) continue; if (!h.found) return turn && look ? lake_fit(w, line, 0) : false;
        const int n = r.n, m = n - 1; const size_t N = r.z.size(); const float lo = std::max(h.bottom, kSeaTop) + .2f, level = std::clamp(w.level, lo, std::max(lo, h.spill - kUnderRim)); std::vector<uint8_t> wet(N, 0); std::vector<int> todo{r.near_(h.at[0], h.at[1])}; wet[static_cast<size_t>(todo[0])] = 1; bool far_ = false; int i0 = n, i1 = 0, j0 = n, j1 = 0;
        while (!todo.empty() && !far_) { const int k = todo.back(); todo.pop_back(); const int i = k % n, j = k / n; far_ = r.edge(k); i0 = std::min(i0, i); i1 = std::max(i1, i); j0 = std::min(j0, j); j1 = std::max(j1, j); round_about(r, k, [&](int q) { if (!wet[static_cast<size_t>(q)] && r.at(q) < level) wet[static_cast<size_t>(q)] = 1, todo.push_back(q); }); } if (far_) continue; if (turn && turn == first && look && (i1 - i0) * s[1] < s[0] / 3 && (j1 - j0) * s[1] < s[0] / 3) return lake_fit(w, line, 0); // it has become much smaller: look more closely
        w.at[0] = h.at[0]; w.at[1] = h.at[1]; w.level = level; w.bottom = h.bottom; w.spill = h.wide ? std::max(h.spill, w.spill) : h.spill;
        const auto corners = [&](int i, int j, auto f) { const size_t k = static_cast<size_t>(j) * static_cast<size_t>(n) + static_cast<size_t>(i); return f(k) + f(k + 1) + f(k + static_cast<size_t>(n)) + f(k + static_cast<size_t>(n) + 1); };
        const auto may = [&](int i, int j) { return i >= 0 && j >= 0 && i < m && j < m && corners(i, j, [&](size_t k) { return wet[k] || r.z[k] >= level ? 1 : 0; }) == 4; }; // all of it is lake, or land that hides the water under it
        std::vector<uint8_t> must(static_cast<size_t>(m) * static_cast<size_t>(m), 0); const auto M = [&](int i, int j) -> uint8_t& { return must[static_cast<size_t>(j) * static_cast<size_t>(m) + static_cast<size_t>(i)]; }; i0 = std::max(0, i0 - 1); j0 = std::max(0, j0 - 1); i1 = std::min(m - 1, i1); j1 = std::min(m - 1, j1); for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) M(i, j) = corners(i, j, [&](size_t k) { return static_cast<int>(wet[k]); }) > 0;
        if (s[1] >= 4) { const std::vector<uint8_t> was = must; i0 = std::max(1, i0 - 1); j0 = std::max(1, j0 - 1); i1 = std::min(m - 2, i1 + 1); j1 = std::min(m - 2, j1 + 1); for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) if (const size_t k = static_cast<size_t>(j) * static_cast<size_t>(m) + static_cast<size_t>(i); !was[k] && (was[k - 1] || was[k + 1] || was[k - static_cast<size_t>(m)] || was[k + static_cast<size_t>(m)]) && may(i, j)) must[k] = 1; } // seen from so far apart a small bay is easily missed
        for (int slack = std::max(6 / s[1], (i1 - i0 + j1 - j0) / 60 + 1);; slack *= 2) { // rows of about the same width become one rectangle, as long as nothing sticks out of the land
            struct G { int a, b, j0, j1, in0, in1; }; std::vector<G> g; std::vector<int> owner(must.size(), 0), open, next; const auto O = [&](int i, int j) -> int& { return owner[static_cast<size_t>(j) * static_cast<size_t>(m) + static_cast<size_t>(i)]; };
            for (int j = j0; j <= j1; ++j) { next.clear(); for (int i = i0; i <= i1;) {
                    if (!M(i, j) || O(i, j)) { ++i; continue; } const int a = i; int b = i + 1; for (int e = b; e < m && e - b <= 2 * slack && !O(e, j) && (M(e, j) || may(e, j)); ++e) if (M(e, j)) b = e + 1; i = b; int into = -1;
                    for (const int k : open) { G& q = g[static_cast<size_t>(k)]; if (q.j1 != j - 1 || q.b <= a || b <= q.a) continue; const int A = std::min(a, q.a), B = std::max(b, q.b), in0 = std::max(a, q.in0), in1 = std::min(b, q.in1); if (in0 - A > slack || B - in1 > slack) continue; bool ok = true; for (int e = A; e < B && ok; ++e) ok = (e >= a && e < b) || (may(e, j) && !O(e, j)); for (int v = q.j0; v < j && ok; ++v) for (int e = A; e < B && ok; ++e) if (e < q.a || e >= q.b) ok = may(e, v) && !O(e, v); if (!ok) continue;
                        for (int v = q.j0; v <= j; ++v) for (int e = A; e < B; ++e) O(e, v) = k + 1; q = {A, B, q.j0, j, in0, in1}; into = k; i = std::max(i, B); break; }
                    if (into < 0) { into = static_cast<int>(g.size()); g.push_back({a, b, j, j, a, b}); for (int e = a; e < b; ++e) O(e, j) = into + 1; } next.push_back(into); } open = next; }
            if (g.size() > 60 && slack < m) continue; w.l.clear(); for (const G& q : g) w.l.push_back({r.x0 + q.a * r.step, r.y0 + q.j0 * r.step, r.x0 + q.b * r.step, r.y0 + (q.j1 + 1) * r.step}); break; }
        if (line) { line->clear(); for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const size_t k = static_cast<size_t>(j) * static_cast<size_t>(n) + static_cast<size_t>(i), c[4] = {k, k + 1, k + static_cast<size_t>(n) + 1, k + static_cast<size_t>(n)}; float p[4][2]; int many = 0; for (size_t e = 0; e < 4; ++e) { const size_t a = c[e], b = c[(e + 1) % 4]; if (wet[a] == wet[b]) continue; const float t = std::clamp((level - r.z[a]) / (r.z[b] - r.z[a]), 0.f, 1.f), ax = r.x(static_cast<int>(a)), ay = r.y(static_cast<int>(a)); p[many][0] = ax + (r.x(static_cast<int>(b)) - ax) * t; p[many++][1] = ay + (r.y(static_cast<int>(b)) - ay) * t; } if (many >= 2) line->push_back({p[0][0], p[0][1], p[1][0], p[1][1]}); if (many == 4) line->push_back({p[2][0], p[2][1], p[3][0], p[3][1]}); } }
        if (!w.l.empty()) lake_box(w); return !w.l.empty() && w.l.size() <= kLakeBoxes;
    } return false;
}
int lake_at(float x, float y) { for (size_t i = 0; i < g_sea.lakes.size(); ++i) if (in_boxes(g_sea.lakes[i], x, y) && height(x, y) < g_sea.lakes[i].level) return static_cast<int>(i); return -1; } // whose water is here? -1: nobody's
float water_top(float x, float y) { float o = 0; for (const Lake& w : g_sea.lakes) if (w.level > o && in_boxes(w, x, y)) o = w.level; return o; } // the mouse meets the water, not the ground below it
float waterline(float x, float y) // for roads: the shore of a lake belongs to it, 40 m far and as long as the land lies no lower than its water
{
    if (g_sea.lakes.empty()) return 0; const float h = height(x, y); float o = 0; for (const Lake& w : g_sea.lakes) if (w.level > o && h < w.level + 4) { const float more = h < w.level ? 0.f : 40.f; if ((w.all[2] < w.all[0] || in_round(w.all, x, y, more)) && std::any_of(w.l.begin(), w.l.end(), [&](const std::array<int, 4>& b) { return in_round(b, x, y, more); })) o = w.level; } return o;
}

// ---- what the user does ----
struct { float r = 60, deep = 6; bool dig = true; int which = -1; float seen[2]{}; double since = 0; uint32_t edits = 0, known = 0; bool looked = false, found = false; int step = 0; Lake water; ShoreLine line; } Lk; // which: the lake that is chosen; the rest: what a click would do here
constexpr float kLakeSmall = 8, kLakeBig = 400, kLakeDeep = 40;
float lake_edge(float x, float y, float a, float r) { const float s = x * .013f + y * .017f; return r * (1 + .11f * std::sin(2 * a + s) + .07f * std::sin(3 * a + 1.7f * s + 1) + .035f * std::sin(5 * a + 2.3f * s + 2)); } // no lake is round
Lake* lake_now() { return Lk.which >= 0 && Lk.which < static_cast<int>(g_sea.lakes.size()) ? &g_sea.lakes[static_cast<size_t>(Lk.which)] : nullptr; }
void lake_choose(int i) { Lk.which = i; Lk.looked = false; if (Lake* const w = lake_now(); w && w->spill <= w->bottom) { Lake q = *w; if (lake_fit(q)) w->bottom = q.bottom, w->spill = q.spill; } } // the plan's file doesn't tell how high it could stand
bool lake_dig(float x, float y, float r, float deep, float* level) // a hollow with a soft shore; uphill the land comes down to it in a slope
{
    float low = 9e9f; for (int i = 0; i < 96; ++i) { const float a = static_cast<float>(i) * kPi / 48, e = lake_edge(x, y, a, r) + 2; low = std::min(low, height(x + std::cos(a) * e, y + std::sin(a) * e)); }
    if (low < kSeaTop + .9f) { say("Too close to the sea: the water would run out", kRed); return false; } if (height(x, y) - low > std::max(6.f, r * .45f)) { say("Too steep for a lake of that size. Make it smaller, or flatten the land first", kRed, 5); return false; }
    const float top = low - .35f, far_ = r * 1.25f + 90; const int steep = g_set.steep; g_set.steep = 0; g_levels = 1; deep = std::max(1.f, std::min({deep, top + 58, r * .45f}));
    over(x - far_, y - far_, x + far_, y + far_, [&](int i, int j, float z, const float*, int) -> float { const float dx = static_cast<float>(i) - x, dy = static_cast<float>(j) - y, d = std::hypot(dx, dy), e = lake_edge(x, y, std::atan2(dy, dx), r), t = d / e, want = t < 1 ? top + .3f - (deep + .3f) * std::pow(1 - t * t, .85f) : top + .3f + (d - e) * .55f; return std::min(0.f, want - z); });
    g_set.steep = steep; g_levels = 0; *level = top;
    // a dug lake has a bottom of golden sand, and a little beach round it that ends softly in what grows there
    const float out_ = std::clamp(r * .12f, 2.f, 9.f); const int soil_ = Paint.soil; const float vary_ = Paint.vary; Paint.vary = .6f; const int x0 = static_cast<int>(std::floor(x - r * 1.25f - out_)), y0 = static_cast<int>(std::floor(y - r * 1.25f - out_)), x1 = static_cast<int>(std::ceil(x + r * 1.25f + out_)), y1 = static_cast<int>(std::ceil(y + r * 1.25f + out_));
    for (int fj = down(y0); fj <= down(y1); ++fj) for (int fi = down(x0); fi <= down(x1); ++fi) { PaintField* field = nullptr; const float (*mix)[3] = nullptr; for (int q = std::max(y0, fj * 64); q <= std::min(y1, fj * 64 + 63); ++q) for (int p = std::max(x0, fi * 64); p <= std::min(x1, fi * 64 + 63); ++p) {
        const float dx = static_cast<float>(p) - x, dy = static_cast<float>(q) - y, k = ease((lake_edge(x, y, std::atan2(dy, dx), r) + out_ - std::hypot(dx, dy)) / out_) * allow_at(p, q); if (k <= .002f) continue; if (!field) field = &touch_paint(fi, fj), mix = wanted_mix(Sand_, fi, fj); const size_t n_ = static_cast<size_t>((q & 63) * 64 + (p & 63)); uint32_t& v = (*field)[n_]; v = painted(v, Sand_, std::min(1.f, k), mix[n_]); } }
    Paint.soil = soil_; Paint.vary = vary_; tiles_round(x, y, r * 1.25f + out_ + 2, wait_for); return true;
}
void lake_press(float x, float y)
{
    sea_done(); if (const int i = lake_at(x, y); i >= 0) { lake_choose(i); return; } if (size_t all = 0; g_sea.lakes.size() >= kLakes || (std::for_each(g_sea.lakes.begin(), g_sea.lakes.end(), [&](const Lake& q) { all += q.l.size(); }), all + 100 > kLakePieces)) { say("That is as many lakes as a map can have", kRed); return; }
    Lake w; const Hollow h = hollow_at(x, y); w.at[0] = h.at[0]; w.at[1] = h.at[1]; w.level = 9e9f; const auto near_ = [&](const Lake& q) { return std::any_of(q.l.begin(), q.l.end(), [&](const std::array<int, 4>& b) { return x > static_cast<float>(b[0]) - 60 && y > static_cast<float>(b[1]) - 60 && x < static_cast<float>(b[2]) + 60 && y < static_cast<float>(b[3]) + 60; }); };
    const bool here = h.found && lake_fit(w, nullptr, h.look) && near_(w); // the water may have run far away: nobody meant that hollow
    if (here) for (size_t i = 0; i < g_sea.lakes.size(); ++i) if (in_boxes(g_sea.lakes[i], w.at[0], w.at[1])) { lake_choose(static_cast<int>(i)); say("Here is its lake: raise its water at the left", kAccent); return; }
    if (!here) { if (height(x, y) <= kSeaTop) { say("Down here is the sea already", kDim); return; } if (!Lk.dig) { say("There is no hollow here to fill", kRed); return; } w = {}; if (!lake_dig(x, y, Lk.r, Lk.deep, &w.level)) return; w.at[0] = x; w.at[1] = y; if (!lake_fit(w)) { say("No water stays here", kRed); return; } }
    touch_sea(); g_sea.lakes.push_back(w); lake_choose(static_cast<int>(g_sea.lakes.size()) - 1); W.at = now(); say(here ? "Filled up!" : "There is your lake!", kAccent);
}
void lake_away() { Lake* const w = lake_now(); if (!w) return; sea_done(); touch_sea(); g_sea.lakes.erase(g_sea.lakes.begin() + Lk.which); lake_choose(-1); sea_done(); say("The water is gone, the hollow stays"); }
void lake_stand(float level) // the water of the chosen lake goes up or down
{
    Lake* const w = lake_now(); if (!w) return; Lake q = *w; q.level = level; if (!lake_fit(q) || q == *w) return; touch_sea(); W.at = now(); g_sea.lakes[static_cast<size_t>(Lk.which)] = q; Lk.looked = false;
}
float lake_low(const Lake& w) { return std::max(w.bottom, kSeaTop) + .3f; } float lake_high(const Lake& w) { return std::max(lake_low(w) + .1f, w.spill - kUnderRim); }
void lake_slider(int id, float t) // 0 how large, 1 how deep, 2 how high the water stands in the chosen lake
{
    if (id == 0) { const float r = kLakeSmall * std::pow(kLakeBig / kLakeSmall, t); Lk.r = r < 50 ? std::round(r) : std::round(r / 5) * 5; settings_changed(); } else if (id == 1) { Lk.deep = std::round((1 + (kLakeDeep - 1) * t * t) * 2) / 2; settings_changed(); } else if (const Lake* const w = lake_now()) lake_stand(lake_low(*w) + (lake_high(*w) - lake_low(*w)) * t);
}
float lake_slides(int id) { if (id == 0) return std::log(Lk.r / kLakeSmall) / std::log(kLakeBig / kLakeSmall); if (id == 1) return std::sqrt((Lk.deep - 1) / (kLakeDeep - 1)); const Lake* const w = lake_now(); return w ? std::clamp((w->level - lake_low(*w)) / (lake_high(*w) - lake_low(*w)), 0.f, 1.f) : 1; }
void plants_drown() // what stands under the water of a lake now goes with the same step, and comes back with it
{
    if (g_sea.lakes.empty() || g_plants.empty()) return; std::vector<int64_t> f; for (const Lake& w : g_sea.lakes) for (const auto& b : w.l) for (int i = b[0] >> 6; i <= b[2] >> 6; ++i) for (int j = b[1] >> 6; j <= b[3] >> 6; ++j) f.push_back(key(i, j)); std::sort(f.begin(), f.end()); f.erase(std::unique(f.begin(), f.end()), f.end());
    std::vector<int> wet(g_plant_kinds.size()); for (size_t i = 0; i < wet.size(); ++i) wet[i] = wet_of(g_plant_kinds[i]); const auto under = [&](const Plant& p) { const float top = water_top(p.at[0], p.at[1]); if (top <= 0 || p.kind >= wet.size() || wet[p.kind] == 2) return false; return height(p.at[0], p.at[1]) < top - (wet[p.kind] == 1 ? 1.3f : .1f); };
    size_t n = 0; for (const int64_t k : f) if (const auto l = g_plants.find(k); l != g_plants.end() && std::any_of(l->second.begin(), l->second.end(), under)) n += std::erase_if(touch_plants(k), under); if (n) { count_plants(); log("[Sculptor] %zu plants went under water", n); }
}
void roads_rise() // the water of a lake stands elsewhere now. A road that would lie in it comes up and becomes a bridge, as over the sea; one that was a bridge over it stays one, also without the water
{
    std::vector<Lake> new_; const auto add = [&](const std::vector<Lake>& a, const std::vector<Lake>& b) { for (const Lake& q : a) if (!q.l.empty() && std::find(b.begin(), b.end(), q) == b.end()) new_.push_back(q); }; add(g_sea.lakes, g_stroke_sea->lakes); add(g_stroke_sea->lakes, g_sea.lakes); if (new_.empty()) return; for (Lake& q : new_) lake_box(q);
    std::vector<int> up, fit; for (size_t i = 0; i < g_roads.ways.size(); ++i) {
        const Way& w = g_roads.ways[i]; if (w.look.sits == ByHeight) continue; const std::vector<Dot> d = dots(w.p, 4); if (std::none_of(d.begin(), d.end(), [&](const Dot& e) { return std::any_of(new_.begin(), new_.end(), [&](const Lake& q) { return in_round(q.all, e.at[0], e.at[1], 40); }); })) continue; if (in_waves(w)) { up.push_back(w.id); continue; }
        const float len = std::max(.1f, d.back().s); Way z = w; find_parts(z); if (z.look.sits == OnGround && std::any_of(d.begin(), d.end(), [&](const Dot& e) { return kind_at(w, e.s / len) == 1 && kind_at(z, e.s / len) == 0 && hangs(w.look, e) > 1.5f; })) { z.look.sits = AsBridge; find_parts(z); }
        const bool tube = std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; }), now_ = std::any_of(z.parts.begin(), z.parts.end(), [](const Stretch& q) { return q.kind == 2; }); if (z.look.sits == w.look.sits && (tube || now_)) continue; bool same_ = z.look.sits == w.look.sits && z.parts.size() == w.parts.size(); for (size_t k = 0; same_ && k < z.parts.size(); ++k) same_ = z.parts[k].kind == w.parts[k].kind && std::fabs(z.parts[k].until - w.parts[k].until) < 8 / len; if (same_) continue;
        touch_roads(); const bool ground = z.look.sits == OnGround; g_roads.ways[i].look.sits = z.look.sits; g_roads.ways[i].parts = std::move(z.parts); if (ground && R.fit) fit.push_back(g_roads.ways[i].id); }
    if (!up.empty()) { touch_roads(); const std::vector<int> rings = come_up(up); if (R.fit) { for (const int n : rings) fit_ring(*node(n)); fit_ways(up); } log("[Sculptor] %zu roads came up out of a lake", up.size()); } if (!fit.empty()) { const KeepRuns keep; for (const int id : fit) fit_way(*way(id)); } if (!g_stroke.empty()) lakes_fit(); // their banks may lie in the water now
}
void lakes_fit() // the land was changed: a lake there follows it, falls in two behind a dam, runs out through a gap, or dries up. Belongs to the same step as the land
{
    if (g_sea.lakes.empty() || g_stroke.empty()) return; std::vector<Lake> keep; bool any = false; int dry = 0, less = 0, now_ = -1;
    for (size_t i = 0; i < g_sea.lakes.size(); ++i) {
        const Lake was = g_sea.lakes[i]; const auto b = whole_box(was); if (static_cast<int>(i) == Lk.which) now_ = static_cast<int>(keep.size());
        if (std::none_of(g_stroke.begin(), g_stroke.end(), [&](const auto& f) { const int x = static_cast<int>(f.first >> 32) * 64, y = static_cast<int>(static_cast<uint32_t>(f.first)) * 64; return x <= b[2] + 64 && x + 64 >= b[0] - 64 && y <= b[3] + 64 && y + 64 >= b[1] - 64; })) { keep.push_back(was); continue; }
        struct P { float z, x, y; }; std::vector<P> low; const int step = std::max(1, static_cast<int>(std::sqrt(boxes_area(was) / 20000))); { Fresh f; for (const auto& e : was.l) for (int y = e[1]; y <= e[3]; y += step) for (int x = e[0]; x <= e[2]; x += step) if (const float z = base_at(x, y) + f.both(x, y)[0]; z < was.level - .1f) low.push_back({z, static_cast<float>(x), static_cast<float>(y)}); } std::sort(low.begin(), low.end(), [](const P& p, const P& q) { return p.z < q.z; }); // where its water stood and still could
        std::vector<Lake> parts; float wide = 8; for (int turn = 0; turn < 14 && !low.empty() && parts.size() < 8; ++turn) { const P p = low.front(); Lake w = was; w.at[0] = p.x; w.at[1] = p.y; const bool ok = lake_fit(w) && std::none_of(parts.begin(), parts.end(), [&](const Lake& q) { return in_boxes(q, w.at[0], w.at[1]); }); if (ok && (parts.empty() || boxes_area(w) >= 20)) parts.push_back(w); else wide *= 2; std::erase_if(low, [&](const P& q) { return (ok && in_boxes(w, q.x, q.y)) || std::hypot(q.x - p.x, q.y - p.y) < wide; }); }
        if (parts.empty()) { any = true; ++dry; continue; } if (parts.size() != 1 || !(parts[0] == was)) any = true; if (parts[0].level < was.level - .05f) ++less; keep.insert(keep.end(), parts.begin(), parts.end());
    }
    for (size_t i = keep.size(); i-- > 0;) if (std::any_of(keep.begin(), keep.end(), [&](const Lake& q) { return &q != &keep[i] && in_boxes(q, keep[i].at[0], keep[i].at[1]) && keep[i].bottom < q.level && (q.level > keep[i].level || (q.level == keep[i].level && &q < &keep[i])); })) { keep.erase(keep.begin() + static_cast<ptrdiff_t>(i)); any = true; if (now_ == static_cast<int>(i)) now_ = -1; else if (now_ > static_cast<int>(i)) --now_; } // two that run together are one: the higher water covers the other
    if (!any) return; touch_sea(); if (keep.size() > kLakes) keep.resize(kLakes); g_sea.lakes = std::move(keep); lake_choose(now_ < static_cast<int>(g_sea.lakes.size()) ? now_ : -1); if (dry) say(dry > 1 ? "Some lakes ran dry" : "The lake ran dry", kDim); else if (less) say("The water found a way out: the lake is lower now", kDim, 5);
}
void lake_look() // what would a click do here? Asked when the mouse rests
{
    if (!g_open || !W.on || W.tool != SeaLake || !E.hit || E.over_ || E.pressing || E.settings) { Lk.looked = false; Lk.since = now(); return; } if (std::hypot(E.at[0] - Lk.seen[0], E.at[1] - Lk.seen[1]) > 1.5f || Lk.edits != g_edits) { Lk.seen[0] = E.at[0]; Lk.seen[1] = E.at[1]; Lk.edits = g_edits; Lk.since = now(); Lk.step = 0; Lk.looked = Lk.found && Lk.known == g_edits && in_boxes(Lk.water, E.at[0], E.at[1]); return; }
    if (Lk.looked) return; if (Lk.found && Lk.known == g_edits && in_boxes(Lk.water, E.at[0], E.at[1])) { Lk.looked = true; return; } if (now() - Lk.since < 120) return; if (!Lk.step) { Lk.known = g_edits; Lk.found = false; Lk.line.clear(); if (const int i = lake_at(E.at[0], E.at[1]); i >= 0) { Lk.looked = true; Lk.water = g_sea.lakes[static_cast<size_t>(i)]; Lk.found = lake_fit(Lk.water, &Lk.line); return; } }
    const Hollow h = hollow_step(E.at[0], E.at[1], static_cast<size_t>(Lk.step++)); if (h.wide && Lk.step < static_cast<int>(kHollowLooks.size())) return; /* one look a tick, so the game goes on in between */ Lk.looked = true; if (!h.found) return; Lake w; w.at[0] = h.at[0]; w.at[1] = h.at[1]; w.level = 9e9f; if (!lake_fit(w, &Lk.line, h.look)) return; const auto b = whole_box(w); Lk.found = E.at[0] > static_cast<float>(b[0]) - 60 && E.at[1] > static_cast<float>(b[1]) - 60 && E.at[0] < static_cast<float>(b[2]) + 60 && E.at[1] < static_cast<float>(b[3]) + 60; Lk.water = w;
}

// ---- the game's list ----
// +0 the waters (44 bytes each), +8 how many, +10 how many fit; +0x138 the 60 x 68 squares of 512 m, column after column: the lowest and the highest water in it, how many, the first; +0xC078 how many squares. The game sorts the map's file into it once.
// A square is changed by one write of four bytes (how many, the first), after its new waters lie ready in the free part of the list: whoever reads the list meanwhile sees the old ones or the new ones, never half of them.
constexpr uint64_t kWaters = 0x092DB3B0, kWatersRead = 0x02923730, kSquaresX = 0x051328B4; constexpr uint8_t kWatersReadIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x68, 0x01};
constexpr size_t kWater = 44, kWaterRoom = 7232, kSquareList = 0x138, kSquareCount = 0xC078; constexpr int kSquaresAcross = 60, kSquaresUp = 68; constexpr uint16_t kSquareMost = 80; // more than so many in one square the game itself does not take
constexpr uint32_t kOurWater = 0x2A5; float our_water(float z) { return std::bit_cast<float>((std::bit_cast<uint32_t>(z) & ~0x3FFu) | kOurWater); } bool is_ours(float z) { return (std::bit_cast<uint32_t>(z) & 0x3FF) == kOurWater; } // the last bits of a lake's height, far less than a centimetre, say that it is one of ours: the builder writes the same
struct { bool good = false, second = false; int tries = 0; uint8_t* home = nullptr; int x0 = 0, y0 = 0; size_t had = 0, half = 0; std::vector<uint8_t> was; std::array<uint8_t, 12ull * kSquaresAcross * kSquaresUp> squares{}, now_{}; std::vector<Lake> shown; std::vector<std::array<int, 3>> tubes; std::vector<int> mine, given; double looked = 0; } Wt; // mine: squares with lakes of ours out of the map's file. given: those that were changed since
#ifdef ATLASVI_TRY
uint8_t g_lake_mark = 4; bool g_lake_count = false;
#else
constexpr uint8_t g_lake_mark = 4; constexpr bool g_lake_count = false;
#endif
bool waters_read() // the list as the game has it now. false: it is not what we know
{
    uint8_t is[sizeof kWatersReadIs]{}; if (!g_base || !careful(is, reinterpret_cast<const void*>(g_base + kWatersRead), sizeof is) || std::memcmp(is, kWatersReadIs, sizeof is) != 0) return false; uint8_t *home = nullptr, *list = nullptr; uint16_t n[2]{}; uint32_t squares = 0; int32_t x0 = 0;
    if (!careful(&home, reinterpret_cast<const void*>(g_base + kWaters), 8) || !home || !careful(&list, home, 8) || !list || !careful(n, home + 8, 4) || !careful(&squares, home + kSquareCount, 4) || !careful(&x0, reinterpret_cast<const void*>(g_base + kSquaresX), 4)) return false;
    if (!n[0] || n[1] != kWaterRoom || n[0] > kWaterRoom - 400 || squares != kSquaresAcross * kSquaresUp || x0 < -19456 || x0 > 0 || (x0 + 19456) % 512) return false; Wt.was.resize(kWater * n[0]); if (!careful(Wt.was.data(), list, Wt.was.size()) || !careful(Wt.squares.data(), home + kSquareList, Wt.squares.size())) return false;
    Wt.mine.clear(); Wt.given.clear(); for (size_t i = 0; i < squares; ++i) { const uint16_t many = get<uint16_t>(Wt.squares.data(), 12 * i + 8), first = get<uint16_t>(Wt.squares.data(), 12 * i + 10); if (many > kSquareMost || (many && first + many > n[0])) return false; for (size_t k = first; k < static_cast<size_t>(first) + many; ++k) if (is_ours(get<float>(Wt.was.data(), kWater * k + 24))) { Wt.mine.push_back(static_cast<int>(i)); break; } }
    Wt.home = home; Wt.x0 = x0; Wt.y0 = -17408; Wt.had = n[0]; Wt.half = (kWaterRoom - n[0]) / 2; Wt.second = false; Wt.now_ = Wt.squares; return true;
}
bool waters_write(uint8_t* list, size_t start, const std::vector<uint8_t>& out, const std::array<uint8_t, 12ull * kSquaresAcross * kSquaresUp>& squares) noexcept
{
    __try {
        if (!out.empty()) std::memcpy(list + kWater * start, out.data(), out.size()); std::atomic_thread_fence(std::memory_order_release); if (g_lake_count) *reinterpret_cast<volatile uint16_t*>(Wt.home + 8) = static_cast<uint16_t>(kWaterRoom);
        for (size_t i = 0; i < squares.size(); i += 12) if (std::memcmp(squares.data() + i, Wt.now_.data() + i, 12) != 0) { uint8_t* const e = Wt.home + kSquareList + i; float z[2], old[2]; std::memcpy(z, squares.data() + i, 8); std::memcpy(old, Wt.now_.data() + i, 8); volatile float* const w = reinterpret_cast<volatile float*>(e); w[0] = std::min(z[0], old[0]); w[1] = std::max(z[1], old[1]); LONG v; std::memcpy(&v, squares.data() + i + 8, 4); InterlockedExchange(reinterpret_cast<volatile LONG*>(e + 8), v); w[0] = z[0]; w[1] = z[1]; }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
std::vector<std::array<int, 3>> tubes() // where tunnels run and meet: a place every 8 m, and how far from it a lake above has to know
{
    std::vector<std::array<int, 3>> o; const auto add = [&](const float* at_, float r) { o.push_back({static_cast<int>(std::lround(at_[0])), static_cast<int>(std::lround(at_[1])), static_cast<int>(r) + 6}); };
    for (const Way& w : g_roads.ways) if (has_tunnel(w)) { const std::vector<Dot> d = dots(w.p, 8); const float len = d.empty() ? 1 : std::max(.1f, d.back().s); for (const Dot& e : d) if (kind_at(w, e.s / len) == 2) add(e.at, w.look.width() / 2); }
    for (const auto& [id, h] : g_halls) { (void)id; add(h.at, h.r); } std::sort(o.begin(), o.end()); return o;
}
bool over_tunnel(const std::vector<std::array<int, 3>>& t, const std::array<int, 4>& b) { return std::any_of(t.begin(), t.end(), [&](const std::array<int, 3>& q) { return q[0] >= b[0] - q[2] && q[0] <= b[2] + q[2] && q[1] >= b[1] - q[2] && q[1] <= b[3] + q[2]; }); }
std::string over_text() // for the builder: the pieces of lakes with a tunnel under them
{
    std::string o; if (g_sea.lakes.empty()) return o; const auto t = tubes(); if (t.empty()) return o;
    for (const Lake& w : g_sea.lakes) for (const auto& b : w.l) if (over_tunnel(t, b)) o += (o.empty() ? "[" : ", [") + std::to_string(b[0]) + ", " + std::to_string(b[1]) + ", " + std::to_string(b[2]) + ", " + std::to_string(b[3]) + "]"; return o;
}
// The game takes the first water of a square that fits a place, and the sea fits up to 200 m above itself: so the lakes come first, or nobody could swim in them. A piece with a tunnel under it (2) fits only
// down to 6 m under its water: people and cars in the tunnel don't swim.
bool waters_give(const std::vector<Lake>& lakes, size_t* pieces) // these lakes and no others of ours
{
    struct Cut { std::array<int, 4> b; float z; bool over; }; std::map<int, std::vector<Cut>> cut; bool full = false; size_t all = 0;
    for (const Lake& w : lakes) for (const auto& e : w.l) for (int c = std::max(0, (e[0] - Wt.x0) >> 9), over = over_tunnel(Wt.tubes, e); c <= std::min(kSquaresAcross - 1, (e[2] - 1 - Wt.x0) >> 9); ++c) for (int q = std::max(0, (e[1] - Wt.y0) >> 9); q <= std::min(kSquaresUp - 1, (e[3] - 1 - Wt.y0) >> 9); ++q) { const int x = Wt.x0 + 512 * c, y = Wt.y0 + 512 * q; cut[c * kSquaresUp + q].push_back({{std::max(e[0], x), std::max(e[1], y), std::min(e[2], x + 512), std::min(e[3], y + 512)}, our_water(w.level), over != 0}); }
    uint8_t* list = nullptr; if (!careful(&list, Wt.home, 8) || !list) return false; const size_t start = Wt.had + (Wt.second ? Wt.half : 0); std::vector<uint8_t> out; auto squares = Wt.squares; std::vector<int> touched = Wt.mine; for (const auto& [k, l] : cut) touched.push_back(k); std::sort(touched.begin(), touched.end()); touched.erase(std::unique(touched.begin(), touched.end()), touched.end());
    for (const int k : touched) {
        const size_t at_ = 12ull * static_cast<size_t>(k), first = start + all; const uint16_t many = get<uint16_t>(Wt.squares.data(), at_ + 8), from = get<uint16_t>(Wt.squares.data(), at_ + 10); float lo = 9e9f, hi = -9e9f; uint16_t n = 0; const auto l = cut.find(k); const size_t want = l == cut.end() ? 0 : l->second.size(); if (all + many + want > Wt.half) { full = true; continue; }
        const uint8_t* like = Wt.was.data(); const auto add = [&](const uint8_t* e) { const float z = get<float>(e, 24); out.insert(out.end(), e, e + kWater); lo = std::min(lo, z); hi = std::max(hi, z); ++n; ++all; }; std::vector<const uint8_t*> others; for (size_t i = from; i < static_cast<size_t>(from) + many; ++i) if (const uint8_t* const e = Wt.was.data() + kWater * i; !is_ours(get<float>(e, 24))) others.push_back(e); if (!others.empty()) like = others[0]; // the sea, and what else the map's file has here
        for (size_t i = 0; i < want; ++i) { if (n + others.size() >= kSquareMost) { full = true; break; } uint8_t e[kWater]; std::memcpy(e, like, kWater); const Cut& q = l->second[i]; for (size_t c = 0; c < 4; ++c) put<int16_t>(e, 2 * c, static_cast<int16_t>(q.b[c])); std::memset(e + 8, q.over ? 0x1B : 0x1A, 4); std::memset(e + 12, 0, 12); put<float>(e, 24, q.z); e[28] = 0; e[41] = static_cast<uint8_t>((e[41] & ~6) | g_lake_mark | (q.over ? 2 : 0)); add(e); }
        for (const uint8_t* const e : others) add(e);
        put<float>(squares.data(), at_, n ? lo : 0); put<float>(squares.data(), at_ + 4, n ? hi : 0); put<uint16_t>(squares.data(), at_ + 8, n); put<uint16_t>(squares.data(), at_ + 10, static_cast<uint16_t>(n ? first : 0));
    }
    if (!waters_write(list, start, out, squares)) return false; Wt.now_ = squares; Wt.second = !Wt.second; Wt.given = std::move(touched); *pieces = all; if (full) say("Too many lakes in one place: some water is missing", kRed, 5); return true;
}
bool waters_stand() // is the list still as we left it? The game may have read it anew
{
    const auto same = [](size_t i) { uint8_t b[12]; return careful(b, Wt.home + kSquareList + i, 12) && std::memcmp(b, Wt.now_.data() + i, 12) == 0; }; uint8_t* home = nullptr; if (!careful(&home, reinterpret_cast<const void*>(g_base + kWaters), 8) || home != Wt.home) return false; for (size_t i = 0; i < Wt.now_.size(); i += 12 * 97) if (!same(i)) return false; return std::all_of(Wt.given.begin(), Wt.given.end(), [&](int k) { return same(12ull * static_cast<size_t>(k)); });
}
void lakes_tick() // the game shows the lakes of the plan, whatever changed them: a click, undo, another map
{
    const double t = now(); bool same = Wt.good && Wt.shown == g_sea.lakes; if (t - Wt.looked < (same || !Wt.good ? 2000 : 0) || Wt.tries > 20) return; Wt.looked = t;
    if (auto n = g_sea.lakes.empty() ? std::vector<std::array<int, 3>>() : tubes(); n != Wt.tubes) { Wt.tubes = std::move(n); same = false; } // a tunnel came, went or moved
    if (!Wt.good || !waters_stand()) { const bool before_ = Wt.good; ++Wt.tries; Wt.good = waters_read(); Wt.shown.clear(); if (!Wt.good) { if (Wt.tries > 20) log("[Sculptor] lakes: the game's list of waters is not as we know it: they show after the next start"); return; } Wt.tries = 0; if (before_) log("[Sculptor] lakes: the game has read its waters anew"); if (g_sea.lakes.empty() && Wt.mine.empty()) return; } else if (same) return;
    size_t n = 0; const double a = now(); if (!waters_give(g_sea.lakes, &n)) { Wt.good = false; Wt.tries = 99; log("[Sculptor] lakes: the game's list of waters can't be written"); return; } Wt.shown = g_sea.lakes; static int told = 0; if (told++ < 200) log("[Sculptor] lakes: %zu, %zu pieces in the game's list, %.2f ms", g_sea.lakes.size(), n, now() - a);
}
