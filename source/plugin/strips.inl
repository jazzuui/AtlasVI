// strips.inl: the roads one draws as real pieces of the game: asphalt, lines, kerbs, bridges with walls and pillars, with light and shadow, also while the editor is closed.
// The game is given blank pieces at its start (88 of them, 448 loose squares each, a list in ATLASVI_STRIPS). Each one is stood where a road is, and its squares are laid along that road in the game's memory.
constexpr uint32_t kStripSquares = kStripPoints / 4; constexpr float kStripReach = 84; constexpr double kStripWait = 12000;
struct Square { float p[4][3]; uint32_t tint, paint; float u[4][2]; float along; };
struct Laid { float at[3]{}; std::vector<Square> q; uint64_t mark = 0; int of = 0; };                        // what one piece shall be
struct Strip { Tile tile{}; uint64_t h[2]{}; int state = 0; double since = 0; uint64_t has = 0, wants = 0; Laid laid; uint8_t* model = nullptr; std::vector<Part> parts; }; // state: 0 not there, 1 ordered, 2 there
std::vector<Strip> g_strips; std::unordered_set<int> g_strips_missing; bool g_strips_work = false; bool real_road(int way_) { return g_strips_work && !g_strips_missing.count(way_); } // can this road be seen as a real one? If not, the editor draws it. -1: the junctions
constexpr uint32_t kDarkPaint = 0xFF0000FF, kLightPaint = 0xFF00FF00, kPalePaint = 0xFFFF0000, kCoarsePaint = 0xFF000000; // the four pictures of the paint: dark asphalt, light asphalt, light concrete, coarse asphalt
constexpr uint32_t tint(int r, int g, int b) { return static_cast<uint32_t>(r) | static_cast<uint32_t>(g) << 8 | static_cast<uint32_t>(b) << 16; }
struct Coat { uint32_t tint, paint; }; constexpr Coat kCoat[Surfaces] = {{tint(255, 255, 255), kDarkPaint}, {tint(170, 170, 170), kLightPaint}, {tint(120, 116, 108), kPalePaint}, {tint(196, 170, 132), kLightPaint}, {tint(168, 112, 68), kLightPaint}, {tint(118, 58, 46), kPalePaint}};
constexpr Coat kWhiteLine{tint(255, 238, 218), kPalePaint}, kYellowLine{tint(255, 176, 24), kPalePaint}, kWall{tint(184, 181, 174), kPalePaint}, kGreen{tint(70, 104, 48), kLightPaint}, kEdge{tint(255, 255, 255), kCoarsePaint}; // kEdge: the coarse strip beside a road, down to the land

void read_strips() // lines: the file's number, the name's number, the name
{
    wchar_t w[600]; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_STRIPS", w, 600); if (!n || n >= 600) return; std::string t; { FILE* f = _wfopen(w, L"rb"); if (!f) { log("[Sculptor] no list of blank road pieces"); return; } char b[4096]; size_t k; while ((k = std::fread(b, 1, sizeof b, f)) > 0) t.append(b, k); std::fclose(f); }
    for (size_t i = 0; i < t.size();) { const size_t e = std::min(t.find('\n', i), t.size()); unsigned long long a = 0; unsigned b = 0; if (std::sscanf(t.substr(i, e - i).c_str(), "%llX %X", &a, &b) == 2 && g_strips.size() < 200) { Strip s; s.tile.number = a; s.tile.name = b; g_strips.push_back(std::move(s)); } i = e + 1; }
    log("[Sculptor] blank road pieces: %zu", g_strips.size());
}
// ---- from a road to squares ----
struct Layer { std::vector<Square> q; float along = 0; void add(const float* a, const float* b, const float* c, const float* d, Coat k, float u0, float u1, float v0, float v1) { Square s; std::memcpy(s.p[0], a, 12); std::memcpy(s.p[1], b, 12); std::memcpy(s.p[2], c, 12); std::memcpy(s.p[3], d, 12); s.tint = k.tint; s.paint = k.paint; const float u[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}}; std::memcpy(s.u, u, sizeof u); s.along = along; q.push_back(s); } };
struct Row_ { float at[3], s, side[2], wide, mid; int kind; };
void across(const Row_& r, float side, float up_, float* o) { o[0] = r.at[0] + r.side[0] * side; o[1] = r.at[1] + r.side[1] * side; o[2] = r.at[2] + up_; }
void band(Layer& l, const Row_& a, const Row_& b, float a0, float za, float a1, float zb, Coat k, float b0, float b1) // between two rows, from side a0 (height za) to side a1 (height zb), seen from above or from the left of its way
{
    l.along = a.s; float p[4][3]; across(a, a0, za, p[0]); across(b, b0, za, p[1]); across(b, b1, zb, p[2]); across(a, a1, zb, p[3]); l.add(p[0], p[1], p[2], p[3], k, a.s, b.s, a0, a0 + std::hypot(a1 - a0, zb - za));
}
Row_ row_at(const std::vector<Row_>& r, float s) { size_t i = 1; while (i + 1 < r.size() && r[i].s < s) ++i; const Row_ &a = r[i - 1], &b = r[i]; const float t = std::clamp((s - a.s) / std::max(.001f, b.s - a.s), 0.f, 1.f); Row_ o = a; for (int k = 0; k < 3; ++k) o.at[k] = a.at[k] + (b.at[k] - a.at[k]) * t; o.s = s; o.side[0] = a.side[0] + (b.side[0] - a.side[0]) * t; o.side[1] = a.side[1] + (b.side[1] - a.side[1]) * t; o.wide = a.wide + (b.wide - a.wide) * t; o.mid = a.mid + (b.mid - a.mid) * t; return o; }
bool ring_end(const Way& w, bool end) { const Node* const n = node(end ? w.to : w.from); return n && n->ring; }
std::vector<Row_> rows_of(const Way& w, float cut0, float cut1) // as few rows as the road's shape allows: long straight parts are one square long
{
    const std::vector<Dot> d = dots(w.p, 2); std::vector<Row_> all, o; if (d.size() < 2) return o; const float len = std::max(.1f, d.back().s); const Level lev = level_of(w); const Taper t0 = taper_at(w, false, len), t1 = taper_at(w, true, len);
    for (const Dot& e : d) { Row_ r{}; std::memcpy(r.at, e.at, 12); r.at[2] = level_z(lev, e.s, len, e.at[2]); r.s = e.s; r.side[0] = e.side[0]; r.side[1] = e.side[1]; width_at(w.look, t0, t1, e.s, len, &r.wide, &r.mid); r.kind = kind_at(w, e.s / len); all.push_back(r); }
    // a sharp corner: the row there reaches as far as both edges need to meet, and the rows that would fold over each other go away
    std::vector<std::pair<float, float>> bare_; for (size_t i = 1; i + 1 < all.size(); ++i) { float u[2] = {all[i].at[0] - all[i - 1].at[0], all[i].at[1] - all[i - 1].at[1]}, v[2] = {all[i + 1].at[0] - all[i].at[0], all[i + 1].at[1] - all[i].at[1]}; const float lu = std::hypot(u[0], u[1]), lv = std::hypot(v[0], v[1]); if (lu < .01f || lv < .01f) continue; for (int k = 0; k < 2; ++k) { u[k] /= lu; v[k] /= lv; }
        const float c = u[0] * v[0] + u[1] * v[1]; if (c > .985f) continue; const float half = std::acos(std::clamp(c, -1.f, 1.f)) / 2, m = std::min(1 / std::max(.01f, std::cos(half)), 3.f); float x = -u[1] - v[1], y = u[0] + v[0]; const float l = std::max(.01f, std::hypot(x, y)); all[i].side[0] = x / l * m; all[i].side[1] = y / l * m; bare_.push_back({all[i].s, std::min((all[i].wide + 1) * std::tan(std::min(half, 1.2f)) + .3f, 30.f)}); }
    if (!bare_.empty()) { std::vector<Row_> keep_; for (size_t i = 0; i < all.size(); ++i) { bool go = false; for (const auto& [at_, r] : bare_) go |= all[i].s != at_ && std::fabs(all[i].s - at_) < r; for (const auto& [at_, r] : bare_) go &= all[i].s != at_; if (!go || !i || i + 1 == all.size()) keep_.push_back(all[i]); } all.swap(keep_); }
    const auto row_too = [&](float s) { for (size_t i = 1; i < all.size(); ++i) if (all[i - 1].s < s - .05f && all[i].s > s + .05f) { const Row_ m = row_at(all, s); all.insert(all.begin() + static_cast<ptrdiff_t>(i), m); return; } }; // one more row exactly where a roundabout's edge is: there the paint begins
    if (ring_end(w, false)) row_too(cut0); if (ring_end(w, true)) row_too(len - cut1);
    for (size_t i = 0; i < all.size();) {
        o.push_back(all[i]); if (i + 1 >= all.size()) break; size_t j = i + 1;
        while (j + 1 < all.size()) { const Row_ &a = all[i], &b = all[j + 1]; if (b.s - a.s > 16 || b.kind != a.kind || std::fabs(b.wide - a.wide) > .02f || std::fabs(b.mid - a.mid) > .02f || a.side[0] * b.side[0] + a.side[1] * b.side[1] < .9995f || (a.s < cut0 && b.s > cut0) || (a.s < len - cut1 && b.s > len - cut1)) break; bool flat_ = true; for (size_t k = i + 1; k <= j && flat_; ++k) { const float t = (all[k].s - a.s) / std::max(.001f, b.s - a.s); for (int c = 0; c < 3; ++c) flat_ &= std::fabs(a.at[c] + (b.at[c] - a.at[c]) * t - all[k].at[c]) < .04f; } if (!flat_) break; ++j; }
        i = j;
    }
    return o;
}
void lay_way(const Way& w, Layer& l)
{
    const float cut0 = road_cut(w, false), cut1 = road_cut(w, true); const std::vector<Row_> r = rows_of(w, cut0, cut1); if (r.size() < 2) return; const Look& k = w.look; const Coat coat = kCoat[std::clamp(k.surface, 0, Surfaces - 1)]; const bool bare = k.surface == 3 || k.surface == 4; const float len = r.back().s; constexpr float up_ = .012f, thin = .15f;
    for (const bool in : {true, false}) { // an open end goes down to the land as well
        const Node* const n = node(in ? w.from : w.to); const Row_ &e = in ? r.front() : r.back(), &c = in ? r[1] : r[r.size() - 2]; if (e.kind != 0 || !n || n->ring || all_arms(*n) != 1) continue; const float dx = e.at[0] - c.at[0], dy = e.at[1] - c.at[1], d = std::max(.01f, std::hypot(dx, dy)); Row_ o1 = e, o2 = e; for (const auto& [o, far_, low] : {std::tuple<Row_*, float, float>{&o1, .8f, .15f}, {&o2, 1.2f, .9f}}) { o->at[0] += dx / d * far_; o->at[1] += dy / d * far_; o->at[2] -= low; }
        const float a = e.wide, a1 = a + .8f, a2 = a + 1.2f; if (in) { band(l, o1, e, -a1, 0, a1, 0, kEdge, -a, a); band(l, o2, o1, -a2, 0, a2, 0, kEdge, -a1, a1); } else { band(l, e, o1, -a, 0, a, 0, kEdge, -a1, a1); band(l, o1, o2, -a1, 0, a1, 0, kEdge, -a2, a2); }
    }
    const bool ring0 = ring_end(w, false), ring1 = ring_end(w, true); // at a roundabout nothing of the paint may reach under it: where both lie at one height it would show
    float pillar = 14;
    for (size_t i = 1; i < r.size(); ++i) {
        const Row_ &a = r[i - 1], &b = r[i]; if (a.kind == 2 || b.kind == 2) continue; const bool bridge = a.kind == 1 && b.kind == 1, lines = !bare && (a.s + b.s) / 2 >= cut0 && (a.s + b.s) / 2 <= len - cut1 && (!ring0 || a.s >= cut0 - .06f) && (!ring1 || b.s <= len - cut1 + .06f); const bool strip = k.back && k.mid >= 2 && !bridge && lines && a.mid > 1 && b.mid > 1;
        if (strip) { band(l, a, b, -a.wide, 0, -a.mid / 2, 0, coat, -b.wide, -b.mid / 2); band(l, a, b, -a.mid / 2, .02f, a.mid / 2, .02f, kGreen, -b.mid / 2, b.mid / 2); band(l, a, b, a.mid / 2, 0, a.wide, 0, coat, b.mid / 2, b.wide); } else { band(l, a, b, -a.wide, 0, 0, 0, coat, -b.wide, 0); band(l, a, b, 0, 0, a.wide, 0, coat, 0, b.wide); }
        if (!bridge) { band(l, a, b, -a.wide - .8f, -.15f, -a.wide, 0, kEdge, -b.wide - .8f, -b.wide); band(l, a, b, a.wide, 0, a.wide + .8f, -.15f, kEdge, b.wide, b.wide + .8f); band(l, a, b, -a.wide - 1.2f, -.9f, -a.wide - .8f, -.15f, kEdge, -b.wide - 1.2f, -b.wide - .8f); band(l, a, b, a.wide + .8f, -.15f, a.wide + 1.2f, -.9f, kEdge, b.wide + .8f, b.wide + 1.2f); }
        else { // walls, sides and the underside
            for (const float g : {-1.f, 1.f}) { const auto wall = [&](float s0, float z0, float s1, float z1) { if (g > 0) band(l, a, b, a.wide + s0, z0, a.wide + s1, z1, kWall, b.wide + s0, b.wide + s1); else band(l, a, b, -a.wide - s1, z1, -a.wide - s0, z0, kWall, -b.wide - s1, -b.wide - s0); }; wall(0, 0, .01f, .85f); wall(.01f, .85f, .3f, .85f); wall(.3f, .85f, .31f, -1.1f); }
            band(l, a, b, a.wide + .31f, -1.1f, -a.wide - .31f, -1.1f, kWall, b.wide + .31f, -b.wide - .31f);
        }
        if (lines) { for (const float g : {-1.f, 1.f}) { const float x = g * (a.wide - k.shoulder * .6f), y = g * (b.wide - k.shoulder * .6f); band(l, a, b, x - thin / 2, up_, x + thin / 2, up_, kWhiteLine, y - thin / 2, y + thin / 2); if (k.back) { const float m = g * (a.mid / 2 + (a.mid < .5f ? .14f : -.2f)), n = g * (b.mid / 2 + (b.mid < .5f ? .14f : -.2f)); band(l, a, b, m - .06f, up_, m + .06f, up_, kYellowLine, n - .06f, n + .06f); } } }
        for (; pillar < b.s; pillar += 28) if (pillar >= a.s && bridge) { // a pillar down to the ground or the sea's floor
            const Row_ m = row_at(r, pillar); const float land = height(m.at[0], m.at[1]), top = m.at[2] - 1.1f, foot = std::max(land - 2, -60.f); if (top - foot < 1.5f) continue; const float hw = std::min(m.wide * .45f, 3.f), hd = .8f; float c[4][2]; for (int e = 0; e < 4; ++e) { const float s = (e == 0 || e == 3 ? -1.f : 1.f) * hw, f = (e < 2 ? -1.f : 1.f) * hd; c[e][0] = m.at[0] + m.side[0] * s + m.side[1] * f; c[e][1] = m.at[1] + m.side[1] * s - m.side[0] * f; }
            for (int e = 0; e < 4; ++e) { const float* p = c[(e + 1) % 4]; const float* q = c[e]; const float v[4][3] = {{p[0], p[1], foot}, {q[0], q[1], foot}, {q[0], q[1], top}, {p[0], p[1], top}}; l.add(v[0], v[1], v[2], v[3], kWall, 0, std::hypot(q[0] - p[0], q[1] - p[1]), 0, top - foot); }
        }
    }
    if (!bare) for (int side = 0; side < 2; ++side) { const int lanes = side ? k.back : k.there; const float o = k.back ? k.mid / 2 : -static_cast<float>(k.there) * k.lane / 2; for (int q = 1; q < lanes; ++q) { const float v = (o + static_cast<float>(q) * k.lane) * (side ? 1.f : -1.f); for (float s = cut0 + 3; s + 3 < len - cut1; s += 9) { const Row_ a = row_at(r, s), b = row_at(r, s + 3); if (a.kind == 2 || std::min(a.wide, b.wide) - k.shoulder - std::fabs(v) < k.lane * .6f) continue; band(l, a, b, v - thin / 2, up_, v + thin / 2, up_, kWhiteLine, v - thin / 2, v + thin / 2); } } }
    if (!bare && k.width() >= 6.5f) for (const bool in : {true, false}) { const float c = in ? cut0 : cut1; if (c <= 0 || len < c + 4 || !(in ? k.back : k.there) || (in ? ring0 : ring1)) continue; const float s = in ? c : len - c - .5f; const Row_ a = row_at(r, s), b = row_at(r, s + .5f); if (a.kind == 2) continue; const float g = in ? 1.f : -1.f, n = k.back ? g * k.mid / 2 : a.wide - k.shoulder, f = k.back ? g * (a.wide - k.shoulder) : k.shoulder - a.wide; band(l, a, b, std::min(n, f), up_, std::max(n, f), up_, kWhiteLine, std::min(n, f), std::max(n, f)); }
}
void lay_node(const Node& n, Layer& l) // a roundabout, or the round, bare middle of a junction
{
    const auto at_ = [&](float a, float r, float up_, float* o) { o[0] = n.at[0] + std::cos(a) * r; o[1] = n.at[1] + std::sin(a) * r; o[2] = n.at[2] + up_; };
    const auto ring = [&](float r0, float z0, float r1, float z1, Coat c, int k) { for (int i = 0; i < k; ++i) { const float a = static_cast<float>(i) * 2 * kPi / static_cast<float>(k), b = a + 2 * kPi / static_cast<float>(k); float p[4][3]; at_(a, r0, z0, p[0]); at_(a, r1, z1, p[1]); at_(b, r1, z1, p[2]); at_(b, r0, z0, p[3]); l.add(p[0], p[1], p[2], p[3], c, r0, r0 + std::hypot(r1 - r0, z1 - z0), a * r1, b * r1); } };
    if (n.ring) { const float w = static_cast<float>(n.lanes) * 2; const Coat c = kCoat[0]; ring(n.radius - w, .01f, n.radius + w, .01f, c, 48); ring(n.radius + w, .01f, n.radius + w + .8f, -.15f, kEdge, 48); ring(n.radius + w + .8f, -.15f, n.radius + w + 1.2f, -.9f, kEdge, 48); ring(n.radius - w - .25f, .16f, n.radius - w, .16f, kWall, 48); ring(n.radius - w, .16f, n.radius - w + .02f, .01f, kWall, 48); ring(n.radius + w - .45f, .035f, n.radius + w - .3f, .035f, kWhiteLine, 48); return; }
    const float r = junction_half(n.id, 0) * 1.12f; if (r <= 0) return; const Way* m = nullptr; for (const Way& w : g_roads.ways) if ((w.from == n.id || w.to == n.id) && (!m || w.look.width() > m->look.width())) m = &w; if (!m) return; const Coat c = kCoat[std::clamp(m->look.surface, 0, Surfaces - 1)]; ring(.02f, .006f, r, .006f, c, 24); if (kind_at(*m, m->from == n.id ? 0.f : 1.f) == 0) ring(r, .006f, r + .8f, -.15f, kEdge, 24), ring(r + .8f, -.15f, r + 1.2f, -.9f, kEdge, 24);
}
uint64_t mix_in(uint64_t h, const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); for (size_t i = 0; i + 8 <= n; i += 8) { uint64_t v; std::memcpy(&v, b + i, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 32; } for (size_t i = n / 8 * 8; i < n; ++i) h = (h ^ b[i]) * 0x100000001B3ull; return h; }
std::vector<Laid> lay_all() // all roads, cut into pieces: each holds what fits and lies close enough together
{
    std::vector<Laid> out; const auto cut = [&](const Layer& l, int of) { Laid now_; const auto done = [&] { if (now_.q.empty()) return; now_.of = of; now_.mark = mix_in(mix_in(1469598103934665603ull, now_.at, 12), now_.q.data(), now_.q.size() * sizeof(Square)); out.push_back(std::move(now_)); now_ = {}; };
        float lo[3]{}, hi[3]{}; for (const Square& s : l.q) { float a[3] = {9e9f, 9e9f, 9e9f}, b[3] = {-9e9f, -9e9f, -9e9f}; for (const auto& p : s.p) for (int k = 0; k < 3; ++k) { a[k] = std::min(a[k], p[k]); b[k] = std::max(b[k], p[k]); } if (!now_.q.empty()) { bool fits = now_.q.size() < kStripSquares; for (int k = 0; k < 3; ++k) fits &= std::max(hi[k], b[k]) - std::min(lo[k], a[k]) < 2 * kStripReach; if (!fits) { for (int k = 0; k < 3; ++k) now_.at[k] = std::round((lo[k] + hi[k]) / 2); done(); } }
            if (now_.q.empty()) { std::memcpy(lo, a, 12); std::memcpy(hi, b, 12); } for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], a[k]); hi[k] = std::max(hi[k], b[k]); } now_.q.push_back(s); } if (!now_.q.empty()) { for (int k = 0; k < 3; ++k) now_.at[k] = std::round((lo[k] + hi[k]) / 2); done(); } };
    for (const Way& w : g_roads.ways) { Layer l; lay_way(w, l); std::stable_sort(l.q.begin(), l.q.end(), [](const Square& a, const Square& b) { return a.along < b.along; }); cut(l, w.id); } { Layer l; for (const Node& n : g_roads.nodes) lay_node(n, l); cut(l, -1); }
    return out;
}
// ---- into the game's memory ----
bool lay_down(Strip& s, bool force) noexcept
{
    __try { return [&] {
        const uint32_t slot = slot_of(s.tile); if (slot == UINT32_MAX) return false; uint8_t* const d = model_at(slot, s.tile); if (!d) { s.model = nullptr; return false; } if (s.model == d && !force && !s.parts.empty() && std::memcmp(s.parts[0].points, s.parts[0].wrote.data(), 128) == 0) return true;
        std::vector<Part> found; if (!read_parts(d, found) || found.size() != 1 || found[0].n != kStripPoints || !found[0].form) return false; const bool fresh = s.model != d || s.parts.size() != 1 || s.parts[0].points != found[0].points; if (fresh) { s.model = d; s.parts = std::move(found); remember(s.parts[0]); } else { s.parts[0].card = found[0].card; s.parts[0].points_where = found[0].points_where; s.parts[0].groups_where = found[0].groups_where; } Part& p = s.parts[0];
        const auto place = [&](int slot_) { return p.points + get<uint32_t>(p.form, 4 * static_cast<size_t>(slot_)); }; uint8_t *const facing_ = place(4), *const tint_ = place(24), *const paint_ = place(25), *const far_ = place(28), *const mid_ = place(29), *const near_ = place(30);
        const Writing writing; static std::vector<V> Q; Q.assign(kStripPoints, {}); const std::vector<Square>& q = s.laid.q; const float* last = q.empty() ? s.laid.at : q.back().p[0];
        for (uint32_t i = 0; i < kStripPoints; ++i) { const uint32_t k = i / 4, c = i % 4; for (int e = 0; e < 3; ++e) Q[i].v[e] = (k < q.size() ? q[k].p[c][e] : last[e]) - s.laid.at[e]; }
        float lo[3] = {9e9f, 9e9f, 9e9f}, hi[3] = {-9e9f, -9e9f, -9e9f}; for (const V& v : Q) for (int e = 0; e < 3; ++e) { lo[e] = std::min(lo[e], v.v[e]); hi[e] = std::max(hi[e], v.v[e]); }
        const int* const ax = kAxes[p.axes]; constexpr float top[3] = {16777215.f, 16777215.f, 65535.f}; float from[3], step[3]; for (int e = 0; e < 3; ++e) { from[e] = lo[ax[e]]; step[e] = std::max((hi[ax[e]] - lo[ax[e]]) / top[e], 1e-7f); put<float>(p.points, 96 + 4 * static_cast<size_t>(e), from[e]); put<float>(p.points, 112 + 4 * static_cast<size_t>(e), step[e]); }
        for (uint32_t i = 0; i < kStripPoints; ++i) { uint64_t c[3]; for (int e = 0; e < 3; ++e) { c[e] = static_cast<uint64_t>(std::clamp(std::floor((static_cast<double>(Q[i].v[ax[e]]) - from[e]) / step[e] + .5), 0., static_cast<double>(top[e]))); Q[i].v[ax[e]] = from[e] + static_cast<float>(c[e]) * step[e]; } const uint64_t w = c[0] << 8 | (c[1] & 0xFF) | (c[1] >> 8) << 32 | c[2] << 48; std::memcpy(p.points + p.place + 8ull * i, &w, 8); }
        for (uint32_t k = 0; k < kStripSquares; ++k) { const bool there = k < q.size(); float n[3] = {0, 0, 1}; if (there) { const auto& a = q[k].p; float x[3], y[3]; for (int e = 0; e < 3; ++e) { x[e] = a[2][e] - a[0][e]; y[e] = a[3][e] - a[1][e]; } n[0] = x[1] * y[2] - x[2] * y[1]; n[1] = x[2] * y[0] - x[0] * y[2]; n[2] = x[0] * y[1] - x[1] * y[0]; }
            const uint32_t f = faced(0x80000000u, n[0], n[1], n[2], false), t = there ? q[k].tint : 0, m = there ? q[k].paint : kDarkPaint; for (uint32_t c = 0; c < 4; ++c) { const uint32_t i = 4 * k + c; std::memcpy(facing_ + 4ull * i, &f, 4); std::memcpy(tint_ + 4ull * i, &t, 4); std::memcpy(paint_ + 4ull * i, &m, 4); const float u = there ? q[k].u[c][0] : 0, v = there ? q[k].u[c][1] : 0, far2[2] = {u / 512, v / 512}, mid2[2] = {u * .036f, v * .036f}, near2[2] = {u, v}; std::memcpy(far_ + 8ull * i, far2, 8); std::memcpy(mid_ + 8ull * i, mid2, 8); std::memcpy(near_ + 8ull * i, near2, 8); } }
        balls(p, Q); std::memcpy(p.wrote.data(), p.points, 128); send({{p.points, p.point_bytes, p.card + static_cast<uint64_t>(p.place), p.points_where}, {p.groups, p.group_bytes, 0, p.groups_where}}); return true; }();
    } __except (EXCEPTION_EXECUTE_HANDLER) { writing_ends(); return false; }
}
void strip_away(Strip& s) { if (s.state == 2) { Stood l; l.h[0] = s.h[0]; l.h[1] = s.h[1]; std::memcpy(l.t.at, s.laid.at, 12); take_away(l); } s.state = 0; s.h[0] = s.h[1] = 0; s.has = 0; }
constexpr float kStripHalf = 96; // a new thing is put down by its lowest point, and a blank piece reaches this far to all sides: that much higher it is found
void strips_tick()
{
    if (g_strips.empty()) return; static double looked = 0; static uint64_t known = 0; static std::vector<Laid> all; static std::unordered_set<int> dropped; const double t = now(); static bool again = true;
    if (t - looked > 200) { // have the roads changed? What a road lies on counts only through its own height
        looked = t; uint64_t h = 7; for (const Way& w : g_roads.ways) { h = mix_in(h, w.p.data(), w.p.size() * sizeof(Bend)); h = mix_in(h, &w.look, sizeof w.look); const int e[3] = {w.id, w.from, w.to}; h = mix_in(h, e, 12); for (const Stretch& q : w.parts) h = mix_in(h, &q, sizeof q); } for (const Node& n : g_roads.nodes) { const float e[7] = {n.at[0], n.at[1], n.at[2], n.radius, static_cast<float>(n.ring), static_cast<float>(n.lanes), static_cast<float>(n.id)}; h = mix_in(h, e, sizeof e); }
        if (h != known) { known = h; all = lay_all(); again = true; } static float seen[2] = {9e9f, 9e9f}; const float x = g_open ? E.x : P.at[0], y = g_open ? E.y : P.at[1]; if (all.size() > g_strips.size() && std::hypot(x - seen[0], y - seen[1]) > 150) { seen[0] = x; seen[1] = y; std::sort(all.begin(), all.end(), [&](const Laid& a, const Laid& b) { return std::hypot(a.at[0] - x, a.at[1] - y) < std::hypot(b.at[0] - x, b.at[1] - y); }); again = true; }
    }
    if (again) { // which piece takes which part: those that hold it already keep it
        again = false; const size_t n = std::min(all.size(), g_strips.size()); dropped.clear(); for (size_t i = n; i < all.size(); ++i) dropped.insert(all[i].of); std::vector<char> used(g_strips.size()), done(n); for (size_t i = 0; i < n; ++i) for (size_t k = 0; k < g_strips.size(); ++k) if (!used[k] && g_strips[k].wants == all[i].mark) { used[k] = done[i] = 1; break; }
        for (size_t i = 0; i < n; ++i) if (!done[i]) { size_t best = SIZE_MAX; float near2 = 9e9f; for (size_t k = 0; k < g_strips.size(); ++k) if (!used[k]) { const float d = g_strips[k].state == 2 ? std::hypot(g_strips[k].laid.at[0] - all[i].at[0], g_strips[k].laid.at[1] - all[i].at[1]) : 1e6f; if (d < near2) { near2 = d; best = k; } } if (best == SIZE_MAX) break; used[best] = 1; Strip& s = g_strips[best]; s.laid = all[i]; s.wants = all[i].mark; if (s.state == 2) { Stood l; l.h[0] = s.h[0]; l.h[1] = s.h[1]; std::memcpy(l.t.at, s.laid.at, 12); set_down(l); } }
        for (size_t k = 0; k < g_strips.size(); ++k) if (!used[k] && g_strips[k].wants) { g_strips[k].wants = 0; g_strips[k].laid = {}; strip_away(g_strips[k]); }
    }
    Strip* ordered = nullptr; for (Strip& s : g_strips) { if (s.state == 1) ordered = &s; if (s.state == 3 && t - s.since > kStripWait + 10000) s.state = 0; } int given = 0; // one that did not come, while the game was still loading for example, is asked for again
    if (ordered) { Strip& s = *ordered; uint64_t h[2]{}; for (const uint64_t mine : {1ull, 0ull}) { Call c; c.v(s.laid.at[0], s.laid.at[1], s.laid.at[2] + kStripHalf).f(12).u(s.tile.number).u(0).u(mine); if (c.go(kFindIt) && (c.c.returns[0] | c.c.returns[1])) { h[0] = c.c.returns[0]; h[1] = c.c.returns[1]; break; } }
        if (h[0] | h[1]) { s.h[0] = h[0]; s.h[1] = h[1]; s.state = 2; Stood l; l.h[0] = h[0]; l.h[1] = h[1]; std::memcpy(l.t.at, s.laid.at, 12); it(l).u(1).go(kFreeze); it(l).u(3000).go(kSeenFrom); it(l).u(0).u(0).u(0).go(kSolid); set_down(l); if (!s.wants) strip_away(s); } else if (t - s.since > kStripWait) { s.state = 3; static int told = 0; if (told++ < 3) log("[Sculptor] the road piece 0x%016llX does not come", static_cast<unsigned long long>(s.tile.number)); } }
    std::unordered_set<int> waits; for (Strip& s : g_strips) { if (!s.wants) continue; if (s.state == 0 && !ordered && !given) { Call c; c.u(s.tile.number).v(s.laid.at[0], s.laid.at[1], s.laid.at[2]).u(0); if (c.go(kMake) && static_cast<uint32_t>(c.c.returns[0])) { s.state = 1; s.since = t; ++given; } } if (s.state == 2 && given < 6) { const bool new_ = s.has != s.wants; if (lay_down(s, new_)) { if (new_) { s.has = s.wants; ++given; static bool told = false; if (!told) { told = g_strips_work = true; log("[Sculptor] roads: the first piece is laid (%zu squares)", s.laid.q.size()); } } } else s.has = 0; } if (!s.has) waits.insert(s.laid.of); }
    g_strips_missing = dropped; g_strips_missing.insert(waits.begin(), waits.end());
}
// ---- is a spot taken? ----
// A blank piece reaches 96 m to all sides, so for the game no spot near a road was ever free, and a car called by phone never came there. Nobody can bump into these pieces: when the game asks whether something stands at a spot, they do not count.
constexpr uint64_t kTaken = 0x03EA00E0, kWalk = 0x00637630, kWorldHere = 0x0AAD4060, kModelAt = 0x04E929D0, kThingOf = 0x00350170; constexpr uint8_t kTakenStart[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x68, 0x44, 0x89, 0xC6};
using Taken_t = uint8_t (*)(const void*, uint32_t, uint32_t, uint32_t, uint8_t, uint8_t, uint8_t, const uint64_t*); Taken_t g_taken = nullptr; // where; which kinds count: the map's own buildings, cars, people, things, loose ones; dead people not; who is passed over
struct Found { const uint8_t* but; bool any; }; using Walk_t = void (*)(const void*, bool (*)(const uint8_t*, Found*), Found*, uint32_t, void*, uint32_t, uint32_t, uint32_t, uint32_t); Walk_t g_walk = nullptr; const uint8_t* (*g_model_at)(uint32_t) = nullptr; const uint8_t* (*g_thing_of)(const uint64_t*) = nullptr;
bool road_piece(const uint8_t* thing) // by the number of its model
{
    const uint8_t* kind = nullptr; std::memcpy(&kind, thing + 0x20, 8); if (!kind) return false; uint32_t at = 0; std::memcpy(&at, kind + 0x5C, 4); const uint8_t* const model = g_model_at(at); if (!model) return false; uint64_t number = 0; std::memcpy(&number, model + 0x60, 8);
    for (const Strip& s : g_strips) if (s.tile.number == number) return true; return false;
}
bool found_there(const uint8_t* thing, Found* f) { if (thing == f->but || road_piece(thing)) return true; f->any = true; return false; } // true: look on
uint8_t taken(const void* where, uint32_t houses, uint32_t cars, uint32_t people, uint8_t things, uint8_t loose, uint8_t no_dead, const uint64_t* but)
{
    const uint8_t r = g_taken(where, houses, cars, people, things, loose, no_dead, but); if (!r || !things || g_strips.empty()) return r; // free, or it is not about things
    if (g_taken(where, houses, cars, people, 0, loose, no_dead, but)) return r;                                                           // a car or somebody stands there
    uint64_t h[2]{}; if (but) std::memcpy(h, but, 16); Found f{h[0] ? g_thing_of(h) : nullptr, false}; g_walk(where, &found_there, &f, 16, reinterpret_cast<void*>(g_base + kWorldHere), 3, 1, loose ? 2u : 0u, 32); return f.any ? r : uint8_t{0};
}
