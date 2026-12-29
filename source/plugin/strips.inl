// strips.inl: the roads one draws as real pieces of the game: asphalt, lines, kerbs, bridges with walls and pillars, with light and shadow, also while the editor is closed.
// The game is given blank pieces at its start (88 of them, 448 loose squares each, a list in ATLASVI_STRIPS). Each one is stood where a road is, and its squares are laid along that road in the game's memory.
constexpr uint32_t kStripSquares = kStripPoints / 4; constexpr float kStripReach = 84; constexpr float kRoadPicture = 1 / (5 * 1.2f); // the paint counts this place 1.2 times (its settings 32 and 33): so one picture of asphalt covers 5 m, about as on the game's own streets. It was 23 m until 2026-12-29, and every road looked smeared from near
 constexpr double kStripWait = 12000;
struct Square { float p[4][3]; uint32_t tint, paint; float u[4][2]; float along; };
struct Laid { float at[3]{}; std::vector<Square> q; uint64_t mark = 0; int of = 0; int bright = 0; };                        // what one piece shall be
struct Strip { Tile tile{}; uint64_t h[2]{}; int state = 0; double since = 0; uint64_t has = 0, wants = 0; Laid laid; uint8_t* model = nullptr; std::vector<Part> parts; int bright = -1; }; // state: 0 not there, 1 ordered, 2 there
std::vector<Strip> g_strips; std::unordered_set<int> g_strips_missing; bool g_strips_work = false; bool real_road(int way_) { return g_strips_work && !g_strips_missing.count(way_); } // can this road be seen as a real one? If not, the editor draws it. -1: the junctions
constexpr uint32_t kConcretePaint = 0xFF0000FF, kLightPaint = 0xFF00FF00, kDarkPaint = 0xFFFF0000, kCoarsePaint = 0xFF000000; // which picture a point shows. Only kDarkPaint is the dark asphalt (made 3.6 times brighter by the settings, for the lines: tint 144 is its own look); the others are the light asphalt, times .8, 1 and 1. Until 2026-12-29 the names of the first and third were mixed up, and asphalt looked like grey sand
constexpr uint32_t tint(int r, int g, int b) { return static_cast<uint32_t>(r) | static_cast<uint32_t>(g) << 8 | static_cast<uint32_t>(b) << 16; }
struct Coat { uint32_t tint, paint; }; Coat kCoat[Surfaces] = {{tint(62, 62, 66), kDarkPaint}, {tint(170, 170, 170), kLightPaint}, {tint(255, 255, 255), kConcretePaint}, {tint(196, 170, 132), kLightPaint}, {tint(168, 112, 68), kLightPaint}, {tint(118, 58, 46), kDarkPaint}};
constexpr Coat kWhiteLine{tint(255, 238, 218), kDarkPaint}, kYellowLine{tint(255, 176, 24), kDarkPaint}, kWall{tint(184, 181, 174), kDarkPaint}, kGreen{tint(70, 104, 48), kLightPaint}, kEdge{tint(150, 141, 126), kCoarsePaint}; // kEdge: the coarse strip beside a road, down to the land

void read_solids();
constexpr size_t kPlans = 10; std::vector<Strip> g_plans; // the last pieces of the list are kept for the blueprint
void read_strips() // lines: the file's number, the name's number, the name
{
    wchar_t w[600]; const DWORD n = GetEnvironmentVariableW(L"ATLASVI_STRIPS", w, 600); if (!n || n >= 600) return; std::string t; { FILE* f = _wfopen(w, L"rb"); if (!f) { log("[Sculptor] no list of blank road pieces"); return; } char b[4096]; size_t k; while ((k = std::fread(b, 1, sizeof b, f)) > 0) t.append(b, k); std::fclose(f); }
    for (size_t i = 0; i < t.size();) { const size_t e = std::min(t.find('\n', i), t.size()); unsigned long long a = 0; unsigned b = 0; if (std::sscanf(t.substr(i, e - i).c_str(), "%llX %X", &a, &b) == 2 && g_strips.size() < 200) { Strip s; s.tile.number = a; s.tile.name = b; g_strips.push_back(std::move(s)); } i = e + 1; }
    log("[Sculptor] blank road pieces: %zu", g_strips.size()); if (g_strips.size() >= 5 * kPlans) { g_plans.assign(g_strips.end() - kPlans, g_strips.end()); g_strips.resize(g_strips.size() - kPlans); } read_solids();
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
void corners(std::vector<Row_>& all)
{
    // a sharp corner: the row there reaches as far as both edges need to meet, and the rows that would fold over each other go away
    std::vector<std::pair<float, float>> bare_; for (size_t i = 1; i + 1 < all.size(); ++i) { float u[2] = {all[i].at[0] - all[i - 1].at[0], all[i].at[1] - all[i - 1].at[1]}, v[2] = {all[i + 1].at[0] - all[i].at[0], all[i + 1].at[1] - all[i].at[1]}; const float lu = std::hypot(u[0], u[1]), lv = std::hypot(v[0], v[1]); if (lu < .01f || lv < .01f) continue; for (int k = 0; k < 2; ++k) { u[k] /= lu; v[k] /= lv; }
        const float c = u[0] * v[0] + u[1] * v[1]; if (c > .985f) continue; const float half = std::acos(std::clamp(c, -1.f, 1.f)) / 2, m = std::min(1 / std::max(.01f, std::cos(half)), 3.f); float x = -u[1] - v[1], y = u[0] + v[0]; const float l = std::max(.01f, std::hypot(x, y)); all[i].side[0] = x / l * m; all[i].side[1] = y / l * m; bare_.push_back({all[i].s, std::min((all[i].wide + 1) * std::tan(std::min(half, 1.2f)) + .3f, 30.f)}); }
    if (!bare_.empty()) { std::vector<Row_> keep_; for (size_t i = 0; i < all.size(); ++i) { bool go = false; for (const auto& [at_, r] : bare_) go |= all[i].s != at_ && std::fabs(all[i].s - at_) < r; for (const auto& [at_, r] : bare_) go &= all[i].s != at_; if (!go || !i || i + 1 == all.size()) keep_.push_back(all[i]); } all.swap(keep_); }
}
std::vector<Row_> rows_of(const Way& w, float cut0, float cut1) // as few rows as the road's shape allows: long straight parts are one square long
{
    const std::vector<Dot> d = dots(w.p, 2); std::vector<Row_> all, o; if (d.size() < 2) return o; const float len = std::max(.1f, d.back().s); const Level lev = level_of(w); const Taper t0 = taper_at(w, false, len), t1 = taper_at(w, true, len);
    for (const Dot& e : d) { Row_ r{}; std::memcpy(r.at, e.at, 12); r.at[2] = level_z(lev, e.s, len, e.at[2]); r.s = e.s; r.side[0] = e.side[0]; r.side[1] = e.side[1]; width_at(w.look, t0, t1, e.s, len, &r.wide, &r.mid); r.kind = kind_at(w, e.s / len); all.push_back(r); }
    corners(all);
    const auto row_too = [&](float s) { for (size_t i = 1; i < all.size(); ++i) if (all[i - 1].s < s - .05f && all[i].s > s + .05f) { const Row_ m = row_at(all, s); all.insert(all.begin() + static_cast<ptrdiff_t>(i), m); return; } }; // one more row exactly where a roundabout's edge is: there the paint begins
    if (ring_end(w, false)) row_too(cut0); if (ring_end(w, true)) row_too(len - cut1);
    for (const Stretch& q : w.parts) if (q.until < 1 && std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& e) { return e.kind == 2; })) row_too(q.until * len); // one at each mouth of a tunnel
    for (size_t i = 0; i < all.size();) {
        o.push_back(all[i]); if (i + 1 >= all.size()) break; size_t j = i + 1;
        while (j + 1 < all.size()) { const Row_ &a = all[i], &b = all[j + 1]; if (b.s - a.s > 16 || b.kind != a.kind || std::fabs(b.wide - a.wide) > .02f || std::fabs(b.mid - a.mid) > .02f || a.side[0] * b.side[0] + a.side[1] * b.side[1] < .9995f || (a.s < cut0 && b.s > cut0) || (a.s < len - cut1 && b.s > len - cut1)) break; bool flat_ = true; for (size_t k = i + 1; k <= j && flat_; ++k) { const float t = (all[k].s - a.s) / std::max(.001f, b.s - a.s); for (int c = 0; c < 3; ++c) flat_ &= std::fabs(a.at[c] + (b.at[c] - a.at[c]) * t - all[k].at[c]) < .04f; } if (!flat_) break; ++j; }
        i = j;
    }
    return o;
}
std::vector<Row_> plan_rows(const Plan& g) // the rows of a blueprint: close together, for it hugs land that is not fitted to it yet
{
    std::vector<Row_> r; const std::vector<Dot> d = dots(g.p, 3); if (d.size() < 2) return r; const float len = std::max(.1f, d.back().s);
    for (const Dot& e : d) { Row_ o{}; std::memcpy(o.at, e.at, 12); o.s = e.s; o.side[0] = e.side[0]; o.side[1] = e.side[1]; o.wide = g.look.width() / 2; o.mid = g.look.mid; width_at(g.look, g.t0, g.t1, e.s, len, &o.wide, &o.mid); for (const Stretch& q : g.parts) if (e.s / len <= q.until + 1e-4f) { o.kind = q.kind; break; } r.push_back(o); } corners(r); return r;
}
constexpr float kRim = .03f; // so little lower lies the outer edge of the strip beside a road; from there it falls off steeply. The land under it lies .12 lower than the road: it meets the steep part, so its edge is a clean line. At .15 it met the flat part, and grass ran over the edge in waves
uint32_t worn(uint32_t t, const float* p) // the lines are not equally fresh everywhere: a little darker here and there, the same wherever two squares meet
{
    if (t != kWhiteLine.tint && t != kYellowLine.tint) return t; uint32_t h = static_cast<uint32_t>(static_cast<int>(std::lround(p[0]))) * 0x9E3779B1u ^ static_cast<uint32_t>(static_cast<int>(std::lround(p[1]))) * 0x85EBCA77u; h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 13; const uint32_t f = 184 + (h & 63);
    return (t & 0xFF) * f / 255 | (t >> 8 & 0xFF) * f / 255 << 8 | (t >> 16 & 0xFF) * f / 255 << 16;
}
float yellow_at(float mid, bool strip) { return strip ? mid / 2 + .2f : std::max(.14f, mid / 2 - .2f); } // how far from the middle: beside a planted strip, not under it
float ragged(float x, float y, float wide) // -1 to 1, the same at the same place of the map: how far the edge of a gravel or dirt road wanders there
{
    const auto dot_ = [](int i, int j) { uint32_t h = static_cast<uint32_t>(i) * 374761393u + static_cast<uint32_t>(j) * 668265263u + 1234567u; h = (h ^ (h >> 13)) * 1274126177u; return static_cast<float>((h ^ (h >> 16)) & 0xFFFF) / 32767.5f - 1; }; x /= wide; y /= wide; const float i = std::floor(x), j = std::floor(y), u = x - i, v = y - j, p = u * u * (3 - 2 * u), q = v * v * (3 - 2 * v); const int a = static_cast<int>(i), b = static_cast<int>(j); return (dot_(a, b) * (1 - p) + dot_(a + 1, b) * p) * (1 - q) + (dot_(a, b + 1) * (1 - p) + dot_(a + 1, b + 1) * p) * q;
}
Coat soft_coat(const Coat& c, const float* at) // the outer edge of such a road takes on some of the ground's colour, where the Paint page knows it
{
    const int x = static_cast<int>(std::lround(at[0])), y = static_cast<int>(std::lround(at[1])); const int64_t k = key(down(x), down(y)); uint32_t v = 0; for (const PaintStroke* const p : {&g_paint, &g_built_paint}) if (const auto f = p->find(k); f != p->end() && !(v >> 24)) v = f->second[static_cast<size_t>((y & 63) * 64 + (x & 63))]; if (v >> 24 < 60) return c;
    const float s = static_cast<float>(v & 255) / 255, m = static_cast<float>(v >> 8 & 255) / 255, g = static_cast<float>(v >> 16 & 255) / 255, l = std::max(0.f, 1 - s - m - g); constexpr float of[4][3] = {{226, 196, 140}, {178, 166, 104}, {128, 142, 70}, {104, 112, 58}}; uint32_t o = c.tint & 0xFF000000; for (int e = 0; e < 3; ++e) { const float want = s * of[0][e] + m * of[1][e] + g * of[2][e] + l * of[3][e], has = static_cast<float>(c.tint >> 8 * e & 255); o |= static_cast<uint32_t>(std::lround(has + (want - has) * .45f)) << 8 * e; } return {o, c.paint};
}
void soft_edge(Layer& l, const Row_& a, const Row_& b, Coat c) // gravel and dirt have no border: they run out under the grass or sand beside them. The land lies .12 lower than the road and comes through somewhere on this gentle slope, every metre somewhere else
{
    for (const float g : {-1.f, 1.f}) {
        const auto rim = [&](const Row_& r, float* in_, float* out_) { float p[3]; across(r, g * r.wide, 0, p); const float n = ragged(p[0], p[1], 5.5f) * .6f + ragged(p[0] + 90, p[1] - 40, 2.3f) * .4f; *in_ = std::max(.3f, r.wide - .75f + .45f * n); *out_ = r.wide + .75f + .75f * n; }; float a0, a1, b0, b1; rim(a, &a0, &a1); rim(b, &b0, &b1); float p[3]; across(a, g * a1, 0, p); const Coat e = soft_coat(c, p);
        const auto lay = [&](float x0, float z0, float x1, float z1, float y0, float y1, Coat k) { if (g > 0) band(l, a, b, x0, z0, x1, z1, k, y0, y1); else band(l, a, b, -x1, z1, -x0, z0, k, -y1, -y0); }; lay(0, 0, a0, 0, 0, b0, c); lay(a0, 0, a1, -.24f, b0, b1, e); lay(a1, -.24f, a1 + .3f, -.9f, b1, b1 + .3f, e); }
}
void facing_(Layer& l, const float (&p)[4][3], const float* want, Coat c, float u, float v) // a square that is seen from the side `want` points to
{
    float a[3], b[3]; for (int k = 0; k < 3; ++k) { a[k] = p[2][k] - p[0][k]; b[k] = p[3][k] - p[1][k]; } const float n = (a[1] * b[2] - a[2] * b[1]) * want[0] + (a[2] * b[0] - a[0] * b[2]) * want[1] + (a[0] * b[1] - a[1] * b[0]) * want[2]; if (n > 0) l.add(p[0], p[1], p[2], p[3], c, 0, u, 0, v); else l.add(p[0], p[3], p[2], p[1], c, 0, v, 0, u);
}
std::vector<std::array<float, 2>> tube_line(bool round, float w, float tall = kTube) // a tunnel from its right wall's foot over the top to the left one's: how far to the side, how high. Round: a short wall, then a half oval, full enough that the tallest truck fits on the outer lane
{
    std::vector<std::array<float, 2>> o{{w, 0}}; if (!round) { o.push_back({w + .01f, tall}); o.push_back({-w - .01f, tall}); } else { const float foot = 2.2f + (tall - kTube) * .3f; constexpr int n = 16; for (int i = 0; i <= n; ++i) { const float t = kPi * static_cast<float>(i) / n, c = std::cos(t), s = std::max(0.f, std::sin(t)); o.push_back({(w + .01f) * (c < 0 ? -1.f : 1.f) * std::pow(std::fabs(c), .8f), foot + (tall - foot) * std::pow(s, .8f)}); } } o.push_back({-w, 0}); return o;
}
constexpr float kWalkUp = .16f; // so high is a sidewalk
void lay_mouth(const Gate& g, Layer& l) // the front of a tunnel: a wall round the opening, as high as the hill behind it
{
    const float in = g.half - .05f, out = in + 4, foot = std::min(0.f, g.fall) - .9f; float top = g.tall + std::max(0.f, g.fall) + .9f; const auto before = [&](float z) { return z < 0 ? foot : z + g.fall; }; /* the opening at the front's outer edge goes on with the slope of its road */ for (int i = -4; i <= 4; ++i) for (const float d : {1.f, 2.5f}) { const float s = out * static_cast<float>(i) / 4; top = std::max(top, std::min(height(g.x + g.nx * d - g.ny * s, g.y + g.ny * d + g.nx * s) - g.z + .4f, g.tall + 6)); }
    const auto at_ = [&](float s, float f, float z, float* o) { o[0] = g.x + g.nx * f - g.ny * s; o[1] = g.y + g.ny * f + g.nx * s; o[2] = g.z + z; }; const float front[3] = {-g.nx, -g.ny, 0}, up[3] = {0, 0, 1}, left[3] = {-g.ny, g.nx, 0}, right[3] = {g.ny, -g.nx, 0};
    const auto wall = [&](float s0, float s1, float z0, float z1) { const float p[4][3]{}; float q[4][3]; std::memcpy(q, p, sizeof q); at_(s0, -kPorch, z0, q[0]); at_(s1, -kPorch, z0, q[1]); at_(s1, -kPorch, z1, q[2]); at_(s0, -kPorch, z1, q[3]); facing_(l, q, front, kWall, s1 - s0, z1 - z0); };
    wall(-out, -in, foot, top); wall(in, out, foot, top); float q[4][3]; std::vector<std::array<float, 2>> line_ = tube_line(g.round, in, g.tall); line_.front()[1] = line_.back()[1] = -.9f; /* deep enough where the road is steep */
    for (size_t i = 1; i < line_.size(); ++i) { const auto &u = line_[i - 1], &v = line_[i]; if (u[0] - v[0] > .03f) { at_(u[0], -kPorch, before(u[1]), q[0]); at_(v[0], -kPorch, before(v[1]), q[1]); at_(v[0], -kPorch, top, q[2]); at_(u[0], -kPorch, top, q[3]); facing_(l, q, front, kWall, u[0] - v[0], top - (u[1] + v[1]) / 2); } // over the opening
        const float side = (u[0] + v[0]) / 2, more = std::hypot(u[0] - v[0], u[1] - v[1]), in_[3] = {g.ny * side, -g.nx * side, u[0] - v[0] > .03f ? -std::fabs(in) : 0}; at_(u[0], -kPorch, before(u[1]), q[0]); at_(u[0], .02f, u[1], q[1]); at_(v[0], .02f, v[1], q[2]); at_(v[0], -kPorch, before(v[1]), q[3]); facing_(l, q, in_, kWall, kPorch, more); } // and into it
    if (g.walk) for (const float s : {-1.f, 1.f}) { const float a = in - 1.75f, b = in; at_(s * a, -kPorch, before(kWalkUp), q[0]); at_(s * b, -kPorch, before(kWalkUp), q[1]); at_(s * b, .02f, kWalkUp, q[2]); at_(s * a, .02f, kWalkUp, q[3]); facing_(l, q, up, kEdge, 1.75f, kPorch); at_(s * a, -kPorch, foot, q[0]); at_(s * b, -kPorch, foot, q[1]); at_(s * b, -kPorch, before(kWalkUp), q[2]); at_(s * a, -kPorch, before(kWalkUp), q[3]); facing_(l, q, front, kEdge, 1.75f, before(kWalkUp) - foot); at_(s * a, -kPorch, foot, q[0]); at_(s * a, .02f, -.3f, q[1]); at_(s * a, .02f, kWalkUp, q[2]); at_(s * a, -kPorch, before(kWalkUp), q[3]); facing_(l, q, s > 0 ? right : left, kEdge, kPorch, .5f); }
    at_(-out, -kPorch, top, q[0]); at_(out, -kPorch, top, q[1]); at_(out, kBack, top, q[2]); at_(-out, kBack, top, q[3]); facing_(l, q, up, kWall, 2 * out, kPorch + kBack);
    const float across_[7] = {-out, -in - .6f, -in / 2, 0, in / 2, in + .6f, out}; float back[2][7]; for (size_t i = 0; i < 7; ++i) for (size_t k = 0; k < 2; ++k) { const float d = k ? 3.4f : 2.5f, s = across_[i], z = height(g.x + g.nx * d - g.ny * s, g.y + g.ny * d + g.nx * s) - g.z - .3f; back[k][i] = i && i < 6 ? std::max(z, g.tall + .35f) : z; }
    for (size_t i = 0; i < 6; ++i) for (size_t k = 0; k < 2; ++k) { const float d0 = k ? 2.5f : kBack - .02f, d1 = k ? 3.4f : 2.5f; at_(across_[i], d0, k ? back[0][i] : top, q[0]); at_(across_[i + 1], d0, k ? back[0][i + 1] : top, q[1]); at_(across_[i + 1], d1, back[k][i + 1], q[2]); at_(across_[i], d1, back[k][i], q[3]); facing_(l, q, up, kWall, across_[i + 1] - across_[i], d1 - d0); } // from its top back into the hill, up or down to just under the grass: on a steep, round hill one saw the sky between them
    for (const float s : {-1.f, 1.f}) { at_(s * out, -kPorch, foot, q[0]); at_(s * out, kBack, foot, q[1]); at_(s * out, kBack, top, q[2]); at_(s * out, -kPorch, top, q[3]); facing_(l, q, s > 0 ? left : right, kWall, kPorch + kBack, top); }
}
#include "halls.inl"
void lay_way(const Way& w, Layer& l, const Plan* blue = nullptr) // blue: as a blueprint
{
    const float cut0 = blue ? blue->cut0 : road_cut(w, false), cut1 = blue ? blue->cut1 : road_cut(w, true); std::vector<Row_> r = blue ? plan_rows(*blue) : rows_of(w, cut0, cut1); if (r.size() < 2) return; const Look& k = w.look; const bool bare = loose(k.surface); const float len = r.back().s;
    if (bare) { // rows close together, for the edge that wanders; and an open end runs out into the ground as well
        std::vector<Row_> o; for (size_t i = 0; i < r.size(); ++i) { if (i && r[i].kind != 1) { const float d = r[i].s - r[i - 1].s; const int n = static_cast<int>(d / 4.5f); for (int q = 1; q <= n; ++q) { const float s = r[i - 1].s + d * static_cast<float>(q) / static_cast<float>(n + 1); Row_ m = row_at({r[i - 1], r[i]}, s); m.kind = r[i].kind == r[i - 1].kind ? r[i].kind : r[i - 1].kind; o.push_back(m); } } o.push_back(r[i]); } r.swap(o);
    } constexpr float up_ = .012f, thin = .15f;
    for (const bool in : {true, false}) { // an open end goes down to the land as well
        const Node* const n = node(in ? w.from : w.to); const Row_ &e = in ? r.front() : r.back(), &c = in ? r[1] : r[r.size() - 2]; if (e.kind != 0 || !n || n->ring || all_arms(*n) != 1) continue; const float dx = e.at[0] - c.at[0], dy = e.at[1] - c.at[1], d = std::max(.01f, std::hypot(dx, dy)); Row_ o1 = e, o2 = e; for (const auto& [o, far_, low] : {std::tuple<Row_*, float, float>{&o1, .8f, kRim}, {&o2, 1.2f, .9f}}) { o->at[0] += dx / d * far_; o->at[1] += dy / d * far_; o->at[2] -= low; }
        if (bare) { Row_ far_ = e; const float n_ = ragged(e.at[0] + 30, e.at[1], 3); far_.at[0] += dx / d * (1.7f + .5f * n_); far_.at[1] += dy / d * (1.7f + .5f * n_); far_.at[2] -= .26f; far_.wide = std::max(.6f, e.wide * (.62f + .12f * n_)); far_.s = e.s + (in ? -1.7f : 1.7f); const Coat c_ = kCoat[std::clamp(k.surface, 0, Surfaces - 1)]; if (in) soft_edge(l, far_, e, c_); else soft_edge(l, e, far_, c_); continue; }
        const float a = e.wide, a1 = a + .8f, a2 = a + 1.2f; if (in) { band(l, o1, e, -a1, 0, a1, 0, kEdge, -a, a); band(l, o2, o1, -a2, 0, a2, 0, kEdge, -a1, a1); } else { band(l, e, o1, -a, 0, a, 0, kEdge, -a1, a1); band(l, o1, o2, -a1, 0, a1, 0, kEdge, -a2, a2); }
        for (const float g : {-1.f, 1.f}) { float p[5][3]; across(e, g * a, 0, p[0]); across(e, g * a1, -kRim, p[1]); across(o1, g * a1, 0, p[2]); across(e, g * a2, -.9f, p[3]); across(o2, g * a2, 0, p[4]); // its two corners, between the end's bank and those of the sides
            const auto up = [&](const float* q0, const float* q1, const float* q2, const float* q3) { const float nz = (q2[0] - q0[0]) * (q3[1] - q1[1]) - (q2[1] - q0[1]) * (q3[0] - q1[0]); if (nz > 0) l.add(q0, q1, q2, q3, kEdge, 0, .8f, 0, .8f); else l.add(q0, q3, q2, q1, kEdge, 0, .8f, 0, .8f); };
            up(p[0], p[1], p[2], p[2]); up(p[1], p[3], p[4], p[2]); }
    }
    const bool ring0 = ring_end(w, false), ring1 = ring_end(w, true); // at a roundabout nothing of the paint may reach under it: where both lie at one height it would show
    float pillar = 14; const Ends rooms = blue ? Ends{} : ends_of(w, len);
    for (size_t i = 1; i < r.size(); ++i) {
        const Row_ &a = r[i - 1], &b = r[i]; const bool tube = a.kind == 2 || b.kind == 2, bridge = a.kind == 1 && b.kind == 1, lines = !bare && (a.s + b.s) / 2 >= cut0 && (a.s + b.s) / 2 <= len - cut1 && (!ring0 || a.s >= cut0 - .06f) && (!ring1 || b.s <= len - cut1 + .06f); const bool strip = k.back && k.mid >= 2 && !bridge && lines && a.mid > 1 && b.mid > 1;
        const float half = strip ? .5f : 0.f; if (strip) band(l, a, b, -a.mid / 2, .02f, a.mid / 2, .02f, kGreen, -b.mid / 2, b.mid / 2);
        if (bare && !bridge && !tube) { soft_edge(l, a, b, kCoat[std::clamp(k.surface, 0, Surfaces - 1)]); continue; }
        const Coat deck = kCoat[std::clamp(top_of(k.surface, bridge || tube), 0, Surfaces - 1)]; for (const float g : {-1.f, 1.f}) { // from the middle out to the edge. The lines lie IN the surface, side by side with it at one height: no shadow under them, nothing that flickers. (The blueprint is see-through and has them on top)
            float a0 = a.mid * half, b0 = b.mid * half; const auto to = [&](float a1, float b1, Coat c) { a1 = std::clamp(a1, a0, a.wide); b1 = std::clamp(b1, b0, b.wide); if (std::max(a1 - a0, b1 - b0) > .001f) { if (g > 0) band(l, a, b, a0, 0, a1, 0, c, b0, b1); else band(l, a, b, -a1, 0, -a0, 0, c, -b1, -b0); } a0 = a1; b0 = b1; };
            if (lines && !blue) { if (k.back) { const float m = yellow_at(a.mid, strip), n = yellow_at(b.mid, strip); to(m - .06f, n - .06f, deck); to(m + .06f, n + .06f, kYellowLine); } const float x = a.wide - k.shoulder * .6f, y = b.wide - k.shoulder * .6f; to(x - thin / 2, y - thin / 2, deck); to(x + thin / 2, y + thin / 2, kWhiteLine); } to(a.wide, b.wide, deck); }
        if (tube) { if (!blue) { // inside: a kerb, walls and the roof; and its outside where too little land lies on it
            const auto wall = [&](float s0, float z0, float s1, float z1, Coat c) { for (const float g : {-1.f, 1.f}) if (g > 0) band(l, a, b, a.wide + s0, z0, a.wide + s1, z1, c, b.wide + s0, b.wide + s1); else band(l, a, b, -a.wide - s1, z1, -a.wide - s0, z0, c, -b.wide - s1, -b.wide - s0); };
            const float out_ = k.side(); if (rooms.near_(a, b)) tube_near(l, a, b, k, rooms); else { if (k.walk) { wall(0, 0, .02f, kWalkUp, kEdge); wall(.02f, kWalkUp, out_, kWalkUp, kEdge); } else wall(0, 0, out_, 0, kEdge); const auto la_ = tube_line(k.round, a.wide + out_, k.tall), lb_ = tube_line(k.round, b.wide + out_, k.tall); for (size_t c = 1; c < la_.size(); ++c) band(l, a, b, la_[c - 1][0], la_[c - 1][1], la_[c][0], la_[c][1], kWall, lb_[c - 1][0], lb_[c][0]); }
            float least = 9e9f; for (const Row_* e : {&a, &b}) for (const float g : {-1.f, 0.f, 1.f}) least = std::min(least, height(e->at[0] + e->side[0] * g * (e->wide + 1), e->at[1] + e->side[1] * g * (e->wide + 1)) - e->at[2]); if (least < k.tall + .6f) { const float o_ = out_ + .4f; band(l, a, b, -a.wide - o_, k.tall + .5f, a.wide + o_, k.tall + .5f, kWall, -b.wide - o_, b.wide + o_); wall(o_, k.tall + .5f, o_ + .01f, -.9f, kWall); } } }
        else if (!bridge) { band(l, a, b, -a.wide - .8f, -kRim, -a.wide, 0, kEdge, -b.wide - .8f, -b.wide); band(l, a, b, a.wide, 0, a.wide + .8f, -kRim, kEdge, b.wide, b.wide + .8f); band(l, a, b, -a.wide - 1.2f, -.9f, -a.wide - .8f, -kRim, kEdge, -b.wide - 1.2f, -b.wide - .8f); band(l, a, b, a.wide + .8f, -kRim, a.wide + 1.2f, -.9f, kEdge, b.wide + .8f, b.wide + 1.2f); }
        else { // walls, sides and the underside
            for (const float g : {-1.f, 1.f}) { const auto wall = [&](float s0, float z0, float s1, float z1) { if (g > 0) band(l, a, b, a.wide + s0, z0, a.wide + s1, z1, kWall, b.wide + s0, b.wide + s1); else band(l, a, b, -a.wide - s1, z1, -a.wide - s0, z0, kWall, -b.wide - s1, -b.wide - s0); }; wall(0, 0, .01f, .85f); wall(.01f, .85f, .3f, .85f); wall(.3f, .85f, .31f, -1.1f); }
            band(l, a, b, a.wide + .31f, -1.1f, -a.wide - .31f, -1.1f, kWall, b.wide + .31f, -b.wide - .31f);
        }
        if (lines && blue) { for (const float g : {-1.f, 1.f}) { const float x = g * (a.wide - k.shoulder * .6f), y = g * (b.wide - k.shoulder * .6f); band(l, a, b, x - thin / 2, up_, x + thin / 2, up_, kWhiteLine, y - thin / 2, y + thin / 2); if (k.back) { const float m = g * yellow_at(a.mid, strip), n = g * yellow_at(b.mid, strip); band(l, a, b, m - .06f, up_, m + .06f, up_, kYellowLine, n - .06f, n + .06f); } } }
        for (; pillar < b.s; pillar += 28) if (pillar >= a.s && bridge) { // a pillar down to the ground or the sea's floor
            const Row_ m = row_at(r, pillar); const float land = height(m.at[0], m.at[1]), top = m.at[2] - 1.1f, foot = std::max(land - 2, -60.f); if (top - foot < 1.5f) continue; const float hw = std::min(m.wide * .45f, 3.f), hd = .8f; float c[4][2]; for (int e = 0; e < 4; ++e) { const float s = (e == 0 || e == 3 ? -1.f : 1.f) * hw, f = (e < 2 ? -1.f : 1.f) * hd; c[e][0] = m.at[0] + m.side[0] * s + m.side[1] * f; c[e][1] = m.at[1] + m.side[1] * s - m.side[0] * f; }
            for (int e = 0; e < 4; ++e) { const float* p = c[(e + 1) % 4]; const float* q = c[e]; const float v[4][3] = {{p[0], p[1], foot}, {q[0], q[1], foot}, {q[0], q[1], top}, {p[0], p[1], top}}; l.add(v[0], v[1], v[2], v[3], kWall, 0, std::hypot(q[0] - p[0], q[1] - p[1]), 0, top - foot); }
        }
    }
    if (!blue) for (const Gate& g : gates_of(w)) lay_mouth(g, l);
    if (!bare) for (int side = 0; side < 2; ++side) { const int lanes = side ? k.back : k.there; const float o = k.back ? k.mid / 2 : -static_cast<float>(k.there) * k.lane / 2; for (int q = 1; q < lanes; ++q) { const float v = (o + static_cast<float>(q) * k.lane) * (side ? 1.f : -1.f); for (float s = cut0 + 3; s + 3 < len - cut1; s += 9) { const Row_ a = row_at(r, s), b = row_at(r, s + 3); if (std::min(a.wide, b.wide) - k.shoulder - std::fabs(v) < k.lane * .6f) continue; { const float z = blue ? up_ : .006f; band(l, a, b, v - thin / 2, z, v + thin / 2, z, kWhiteLine, v - thin / 2, v + thin / 2); } } } }
    if (!bare && k.width() >= 6.5f) for (const bool in : {true, false}) { const float c = in ? cut0 : cut1; if (c <= 0 || len < c + 4 || !(in ? k.back : k.there) || (in ? ring0 : ring1)) continue; const float s = in ? c : len - c - .5f; const Row_ a = row_at(r, s), b = row_at(r, s + .5f); if (a.kind == 2) continue; const float g = in ? 1.f : -1.f, n = k.back ? g * k.mid / 2 : a.wide - k.shoulder, f = k.back ? g * (a.wide - k.shoulder) : k.shoulder - a.wide; band(l, a, b, std::min(n, f), up_, std::max(n, f), up_, kWhiteLine, std::min(n, f), std::max(n, f)); }
}
void lay_node(const Node& n, Layer& l) // a roundabout, or the round, bare middle of a junction
{
    const auto at_ = [&](float a, float r, float up_, float* o) { o[0] = n.at[0] + std::cos(a) * r; o[1] = n.at[1] + std::sin(a) * r; o[2] = n.at[2] + up_; };
    const auto ring = [&](float r0, float z0, float r1, float z1, Coat c, int k) { for (int i = 0; i < k; ++i) { const float a = static_cast<float>(i) * 2 * kPi / static_cast<float>(k), b = a + 2 * kPi / static_cast<float>(k); float p[4][3]; at_(a, r0, z0, p[0]); at_(a, r1, z1, p[1]); at_(b, r1, z1, p[2]); at_(b, r0, z0, p[3]); l.add(p[0], p[1], p[2], p[3], c, r0, r0 + std::hypot(r1 - r0, z1 - z0), a * r1, b * r1); } };
    if (n.ring) { const float w = static_cast<float>(n.lanes) * 2; const Coat c = kCoat[0]; ring(n.radius - w, .01f, n.radius + w, .01f, c, 48); ring(n.radius + w, .01f, n.radius + w + .8f, -kRim, kEdge, 48); ring(n.radius + w + .8f, -kRim, n.radius + w + 1.2f, -.9f, kEdge, 48); ring(n.radius - w - .25f, .16f, n.radius - w, .16f, kWall, 48); ring(n.radius - w, .16f, n.radius - w + .02f, .01f, kWall, 48); ring(n.radius + w - .45f, .035f, n.radius + w - .3f, .035f, kWhiteLine, 48); return; }
    const float r = junction_half(n.id, 0) * 1.12f; if (r <= 0) return; const Way* m = nullptr; for (const Way& w : g_roads.ways) if ((w.from == n.id || w.to == n.id) && (!m || w.look.width() > m->look.width())) m = &w; if (!m) return; const Coat c = kCoat[std::clamp(top_of(m->look.surface, kind_at(*m, m->from == n.id ? 0.f : 1.f)), 0, Surfaces - 1)]; ring(.02f, .006f, r, .006f, c, 24); if (kind_at(*m, m->from == n.id ? 0.f : 1.f) == 0) ring(r, .006f, r + .8f, -kRim, kEdge, 24), ring(r + .8f, -kRim, r + 1.2f, -.9f, kEdge, 24);
}
uint64_t mix_in(uint64_t h, const void* p, size_t n) { const uint8_t* b = static_cast<const uint8_t*>(p); for (size_t i = 0; i + 8 <= n; i += 8) { uint64_t v; std::memcpy(&v, b + i, 8); h = (h ^ v) * 0x9E3779B97F4A7C15ull; h ^= h >> 32; } for (size_t i = n / 8 * 8; i < n; ++i) h = (h ^ b[i]) * 0x100000001B3ull; return h; }
void cut_up(const Layer& l, int of, std::vector<Laid>& out) // into pieces: each holds what fits and lies close enough together
{
    Laid now_; const auto done = [&] { if (now_.q.empty()) return; now_.of = of; now_.mark = mix_in(mix_in(1469598103934665603ull, now_.at, 12), now_.q.data(), now_.q.size() * sizeof(Square)); out.push_back(std::move(now_)); now_ = {}; };
        float lo[3]{}, hi[3]{}; for (const Square& s : l.q) { float a[3] = {9e9f, 9e9f, 9e9f}, b[3] = {-9e9f, -9e9f, -9e9f}; for (const auto& p : s.p) for (int k = 0; k < 3; ++k) { a[k] = std::min(a[k], p[k]); b[k] = std::max(b[k], p[k]); } if (!now_.q.empty()) { bool fits = now_.q.size() < kStripSquares; for (int k = 0; k < 3; ++k) fits &= std::max(hi[k], b[k]) - std::min(lo[k], a[k]) < 2 * kStripReach; if (!fits) { for (int k = 0; k < 3; ++k) now_.at[k] = std::round((lo[k] + hi[k]) / 2); done(); } }
            if (now_.q.empty()) { std::memcpy(lo, a, 12); std::memcpy(hi, b, 12); } for (int k = 0; k < 3; ++k) { lo[k] = std::min(lo[k], a[k]); hi[k] = std::max(hi[k], b[k]); } now_.q.push_back(s); } if (!now_.q.empty()) { for (int k = 0; k < 3; ++k) now_.at[k] = std::round((lo[k] + hi[k]) / 2); done(); }
}
std::vector<Laid> lay_all() // all roads
{
    std::vector<Laid> out; const auto cut = [&](const Layer& l, int of) { cut_up(l, of, out); };
    find_halls(); for (const Way& w : g_roads.ways) { Layer l; lay_way(w, l); std::stable_sort(l.q.begin(), l.q.end(), [](const Square& a, const Square& b) { return a.along < b.along; }); cut(l, w.id); } { Layer l; for (const Node& n : g_roads.nodes) { lay_node(n, l); if (const auto h = g_halls.find(n.id); h != g_halls.end()) lay_hall(h->second, std::max(.02f, junction_half(n.id, 0) * 1.12f), l); } cut(l, -1); }
    return out;
}
// ---- into the game's memory ----
void size_told(uint8_t* d, const float* lo, const float* hi) noexcept // the model has a box of its own, inside of the big one: with that of the blank piece (32 m by 56 m, flat) the game left a road out as soon as its middle was out of the picture
{
    const uint8_t* const l = get<const uint8_t*>(d, 0x50); if (!l) return; const uint8_t* const* const models = get<const uint8_t* const*>(l, 0); if (!models || get<uint16_t>(l, 8) != 1 || !models[0]) return; uint8_t* const b = get<uint8_t*>(models[0], 0x18); if (!b) return;
    const float v[8] = {lo[0], lo[1], lo[2], lo[0], hi[0], hi[1], hi[2], hi[0]}; std::memcpy(b, v, 32);
}
bool lay_down(Strip& s, bool force) noexcept
{
    __try { return [&] {
        const uint32_t slot = slot_of(s.tile); if (slot == UINT32_MAX) return false; uint8_t* const d = model_at(slot, s.tile); if (!d) { s.model = nullptr; return false; } if (s.model == d && !force && !s.parts.empty() && std::memcmp(s.parts[0].points, s.parts[0].wrote.data(), 128) == 0) return true;
        std::vector<Part> found; if (!read_parts(d, found) || found.size() != 1 || found[0].n != kStripPoints || !found[0].form) return false; const bool fresh = s.model != d || s.parts.size() != 1 || s.parts[0].points != found[0].points; if (fresh) { s.model = d; s.parts = std::move(found); remember(s.parts[0]); } else { s.parts[0].card = found[0].card; s.parts[0].points_where = found[0].points_where; s.parts[0].groups_where = found[0].groups_where; } Part& p = s.parts[0];
        const auto place = [&](int slot_) { return p.points + get<uint32_t>(p.form, 4 * static_cast<size_t>(slot_)); }; uint8_t *const facing_ = place(4), *const tint_ = place(24), *const paint_ = place(25), *const far_ = place(28), *const mid_ = place(29), *const near_ = place(30);
        const Writing writing; static std::vector<V> Q; Q.assign(kStripPoints, {}); const std::vector<Square>& q = s.laid.q; const float* last = q.empty() ? s.laid.at : q.back().p[0];
        for (uint32_t i = 0; i < kStripPoints; ++i) { const uint32_t k = i / 4, c = i % 4; for (int e = 0; e < 3; ++e) Q[i].v[e] = (k < q.size() ? q[k].p[c][e] : last[e]) - s.laid.at[e]; }
        float lo[3] = {9e9f, 9e9f, 9e9f}, hi[3] = {-9e9f, -9e9f, -9e9f}; for (const V& v : Q) for (int e = 0; e < 3; ++e) { lo[e] = std::min(lo[e], v.v[e]); hi[e] = std::max(hi[e], v.v[e]); }
        size_told(d, lo, hi);
        const int* const ax = kAxes[p.axes]; constexpr float top[3] = {16777215.f, 16777215.f, 65535.f}; float from[3], step[3]; for (int e = 0; e < 3; ++e) { from[e] = lo[ax[e]]; step[e] = std::max((hi[ax[e]] - lo[ax[e]]) / top[e], 1e-7f); put<float>(p.points, 96 + 4 * static_cast<size_t>(e), from[e]); put<float>(p.points, 112 + 4 * static_cast<size_t>(e), step[e]); }
        for (uint32_t i = 0; i < kStripPoints; ++i) { uint64_t c[3]; for (int e = 0; e < 3; ++e) { c[e] = static_cast<uint64_t>(std::clamp(std::floor((static_cast<double>(Q[i].v[ax[e]]) - from[e]) / step[e] + .5), 0., static_cast<double>(top[e]))); Q[i].v[ax[e]] = from[e] + static_cast<float>(c[e]) * step[e]; } const uint64_t w = c[0] << 8 | (c[1] & 0xFF) | (c[1] >> 8) << 32 | c[2] << 48; std::memcpy(p.points + p.place + 8ull * i, &w, 8); }
        for (uint32_t k = 0; k < kStripSquares; ++k) { const bool there = k < q.size(); float n[3] = {0, 0, 1}; if (there) { const auto& a = q[k].p; float x[3], y[3]; for (int e = 0; e < 3; ++e) { x[e] = a[2][e] - a[0][e]; y[e] = a[3][e] - a[1][e]; } n[0] = x[1] * y[2] - x[2] * y[1]; n[1] = x[2] * y[0] - x[0] * y[2]; n[2] = x[0] * y[1] - x[1] * y[0]; }
            const uint32_t f = faced(0x80000000u, n[0], n[1], n[2], false), t0 = there ? q[k].tint : 0, m = there ? q[k].paint : kDarkPaint; for (uint32_t c = 0; c < 4; ++c) { const uint32_t i = 4 * k + c, t = there ? worn(t0, q[k].p[c]) : 0; std::memcpy(facing_ + 4ull * i, &f, 4); std::memcpy(tint_ + 4ull * i, &t, 4); std::memcpy(paint_ + 4ull * i, &m, 4); const float u = there ? q[k].u[c][0] : 0, v = there ? q[k].u[c][1] : 0, far2[2] = {u / 512, v / 512}, mid2[2] = {u * kRoadPicture, v * kRoadPicture}, near2[2] = {u, v}; std::memcpy(far_ + 8ull * i, far2, 8); std::memcpy(mid_ + 8ull * i, mid2, 8); std::memcpy(near_ + 8ull * i, near2, 8); } }
        balls(p, Q); std::memcpy(p.wrote.data(), p.points, 128); send({{p.points, p.point_bytes, p.card + static_cast<uint64_t>(p.place), p.points_where}, {p.groups, p.group_bytes, 0, p.groups_where}}); return true; }();
    } __except (EXCEPTION_EXECUTE_HANDLER) { writing_ends(); return false; }
}
void strip_away(Strip& s) { if (s.state == 2) { Stood l; l.h[0] = s.h[0]; l.h[1] = s.h[1]; std::memcpy(l.t.at, s.laid.at, 12); take_away(l); } s.state = 0; s.h[0] = s.h[1] = 0; s.has = 0; }
constexpr float kStripHalf = 96; // a new thing is put down by its lowest point, and a blank piece reaches this far to all sides: that much higher it is found
// ---- solid roads ----
// A road piece is only drawn: one would walk on the land under it and fall through a bridge. So each piece has an unseen twin that is solid: a model of our own (the list ATLASVI_ROAD_SOLIDS, or solids.txt beside the list of the pieces)
// whose solid part has the same 448 loose squares, in a box of 96 m to all sides, and a tree in which every node covers the whole box. Its points are written again whenever the piece is laid: deck, kerbs, walls and pillars.
struct Solid { Tile tile{}; uint64_t h[2]{}; int state = 0; double since = 0, looked = 0; uint64_t has = 0; float at[3]{}; int16_t mark[3]{}; }; // state: 0 not there, 1 ordered, 2 there, 3 it did not come
std::vector<Solid> g_solids; bool firm_roads() { return !g_solids.empty(); } constexpr uint32_t kSolidPoints = kStripPoints + 2; // two more points that no triangle uses give the box its size
void read_solids()
{
    wchar_t w[600]; DWORD n = GetEnvironmentVariableW(L"ATLASVI_ROAD_SOLIDS", w, 600); std::wstring p; if (n && n < 600) p = w; else { n = GetEnvironmentVariableW(L"ATLASVI_STRIPS", w, 600); if (!n || n >= 600) return; p = w; const size_t s = p.find_last_of(L"\\/"); if (s == std::wstring::npos) return; p = p.substr(0, s + 1) + L"solids.txt"; }
    std::string t; { FILE* f = _wfopen(p.c_str(), L"rb"); if (!f) return; char b[4096]; size_t k; while ((k = std::fread(b, 1, sizeof b, f)) > 0) t.append(b, k); std::fclose(f); }
    for (size_t i = 0; i < t.size();) { const size_t e = std::min(t.find('\n', i), t.size()); unsigned long long a = 0; unsigned b = 0; if (std::sscanf(t.substr(i, e - i).c_str(), "%llX %X", &a, &b) == 2 && g_solids.size() < g_strips.size()) { Solid s; s.tile.number = a; s.tile.name = b; g_solids.push_back(std::move(s)); } i = e + 1; }
    log("[Sculptor] solid twins for the road pieces: %zu", g_solids.size());
}
int16_t* solid_points(const Solid& s, float* step, float* mid) noexcept // where the twin's solid part keeps its points while its model is in memory
{
    __try { return [&]() -> int16_t* {
        const uint32_t slot = slot_of(s.tile); if (slot == UINT32_MAX) return nullptr; const uint8_t* const d = model_at(slot, s.tile); if (!d) return nullptr;
        const uint8_t* const root = get<const uint8_t*>(d, 0xC8); if (!root || root[0x10] != 6) return nullptr; const uint8_t* const* const kids = get<const uint8_t* const*>(root, 0x70); if (!kids) return nullptr;
        const uint8_t* const c = kids[0]; if (!c || c[0x10] != 5 || get<uint32_t>(c, 0xD0) != kSolidPoints || get<uint32_t>(c, 0xD4) != kStripPoints / 2) return nullptr;
        std::memcpy(step, c + 0x90, 12); std::memcpy(mid, c + 0xA0, 12); return get<int16_t*>(c, 0xB0); }();
    } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
bool solid_write(Solid& s, const Laid& l) noexcept
{
    float step[3], mid[3]; int16_t* const p = solid_points(s, step, mid); if (!p || step[0] <= 0 || step[1] <= 0 || step[2] <= 0) return false;
    __try {
        for (uint32_t i = 0; i < kStripPoints; ++i) {
            const uint32_t k = i / 4, c = i % 4; float v[3]; if (k < l.q.size()) for (int e = 0; e < 3; ++e) v[e] = l.q[k].p[c][e] - l.at[e]; else { v[0] = c == 1 || c == 2 ? .02f : 0; v[1] = c >= 2 ? .02f : 0; v[2] = -90; } // a square that is not needed: tiny and deep down
            for (int e = 0; e < 3; ++e) p[3 * i + e] = static_cast<int16_t>(std::clamp(std::lround((v[e] - mid[e]) / step[e]), -32767l, 32767l));
        }
        std::memcpy(s.mark, p, sizeof s.mark); return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
uint64_t solid_stuff(Solid& s, uint64_t to) noexcept // what the twin is made of, read, and set to another when `to` isn't 0. The lower 16 bits are the material, the rest its marks
{
    __try { const uint32_t slot = slot_of(s.tile); if (slot == UINT32_MAX) return 0; const uint8_t* const d = model_at(slot, s.tile); if (!d) return 0; const uint8_t* const root = get<const uint8_t*>(d, 0xC8); if (!root) return 0; const uint8_t* const c = get<const uint8_t* const*>(root, 0x70)[0]; if (!c || c[0x10] != 5) return 0; uint64_t* const w = get<uint64_t*>(c, 0xF0); if (!w) return 0; if (to) *w = to; return *w; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
bool solid_kept(const Solid& s) noexcept { float a[3], b[3]; const int16_t* const p = solid_points(s, a, b); if (!p) return true; __try { return std::memcmp(p, s.mark, sizeof s.mark) == 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return true; } } // false: the model was read afresh, its points are the blank ones again
void solids_tick(double t)
{
    if (g_solids.empty()) return; Solid* ordered = nullptr; for (Solid& s : g_solids) if (s.state == 1) ordered = &s;
    const auto stood = [](const Solid& s) { Stood l; l.h[0] = s.h[0]; l.h[1] = s.h[1]; std::memcpy(l.t.at, s.at, 12); return l; };
    if (ordered) { Solid& s = *ordered; uint64_t h[2]{}; for (const uint64_t mine : {1ull, 0ull}) { Call c; c.v(s.at[0], s.at[1], s.at[2] + kStripHalf).f(12).u(s.tile.number).u(0).u(mine); if (c.go(kFindIt) && (c.c.returns[0] | c.c.returns[1])) { h[0] = c.c.returns[0]; h[1] = c.c.returns[1]; break; } }
        if (h[0] | h[1]) { s.h[0] = h[0]; s.h[1] = h[1]; s.state = 2; s.has = 0; const Stood l = stood(s); it(l).u(1).go(kFreeze); it(l).u(0).go(kVisible); set_down(l); }
        else if (t - s.since > kStripWait) { s.state = 3; s.since = t; static int told = 0; if (told++ < 3) log("[Sculptor] the solid twin 0x%016llX does not come: its road piece stays a picture", static_cast<unsigned long long>(s.tile.number)); } }
    int written = 0;
    for (size_t i = 0; i < g_solids.size() && i < g_strips.size(); ++i) {
        Solid& s = g_solids[i]; const Strip& r = g_strips[i]; const bool want = r.state == 2 && r.wants && r.has == r.wants;
        if (s.state == 3 && t - s.since > 30000) s.state = 0;
        if (s.state == 0 && want && !ordered) { std::memcpy(s.at, r.laid.at, 12); Call c; c.u(s.tile.number).v(s.at[0], s.at[1], s.at[2]).u(0); if (c.go(kMake) && static_cast<uint32_t>(c.c.returns[0])) { s.state = 1; s.since = t; ordered = &s; } }
        else if (s.state == 2 && !r.wants) { Stood l = stood(s); take_away(l); s.state = 0; s.h[0] = s.h[1] = 0; s.has = 0; }
        else if (s.state == 2 && want && s.has != r.has && written < 4) { std::memcpy(s.at, r.laid.at, 12); set_down(stood(s)); if (solid_write(s, r.laid)) { s.has = r.has; s.looked = t; ++written; static bool told = false; if (!told) { told = true; log("[Sculptor] roads: the first piece is solid (%zu squares)", r.laid.q.size()); } } }
        else if (s.state == 2 && want && t - s.looked > 2000) { s.looked = t; if (!solid_kept(s)) s.has = 0; }
    }
}
// ---- the blueprint ----
// What one is about to build is the real road already, with its asphalt, lines, walls and pillars, only see-through: light blue while it is drawn or about to change, lighter still when picked, red when it is about to go. It hugs the land, for the land is only fitted to a road once the road is there.
int g_plan_alpha = 135, g_line_alpha = 225; constexpr uint64_t kAlpha = 0xE2618458F20896D4; // how strong the surface and the lines are, of 255. A piece has one strength, so the two lie in pieces of their own
struct Ink { uint32_t deck, wall, line; }; constexpr Ink kPlanInk[4] = {{0, 0, 0}, {tint(22, 128, 255), tint(16, 104, 225), tint(120, 210, 255)}, {tint(255, 80, 64), tint(225, 62, 50), tint(255, 190, 180)}, {tint(110, 240, 250), tint(84, 205, 225), tint(215, 255, 255)}};
void lay_plan(const Plan& g, Layer& l, Layer& m)
{
    Way w; w.look = g.look; Layer all; lay_way(w, all, &g); if (all.q.empty()) return; const Ink ink = kPlanInk[std::clamp(g.mark, 1, 3)]; const float len = std::max(.1f, dots(g.p, 6).back().s);
    const auto kind = [&](float s) { for (const Stretch& q : g.parts) if (s / len <= q.until + 1e-4f) return static_cast<int>(q.kind); return 0; };
    const auto tube = [&](float s) { return kind(s - 1.5f) == 2 || kind(s) == 2 || kind(s + 1.5f) == 2; }; // at a tunnel's mouth the land jumps up to the hill: there the mark stays down on the road. It stood in the mouth like a curtain
    for (const Square& s : all.q) {
        if (s.paint == kEdge.paint && s.tint == kEdge.tint) continue; const bool line_ = s.tint == kWhiteLine.tint || s.tint == kYellowLine.tint, land = kind(s.along + .5f) == 0; // the banks beside the road stay out
        const float wide = std::max(std::hypot(s.p[3][0] - s.p[0][0], s.p[3][1] - s.p[0][1]), std::hypot(s.p[2][0] - s.p[1][0], s.p[2][1] - s.p[1][1])); const int n = land && !line_ ? std::clamp(static_cast<int>(std::ceil(wide / 2.4f)), 1, 6) : 1;
        for (int q = 0; q < n; ++q) {
            Square o = s; o.paint = kDarkPaint; o.tint = line_ ? ink.line : s.tint == kWall.tint ? ink.wall : ink.deck; const float a = static_cast<float>(q) / static_cast<float>(n), b = static_cast<float>(q + 1) / static_cast<float>(n);
            for (int e = 0; e < 3; ++e) { o.p[0][e] = s.p[0][e] + (s.p[3][e] - s.p[0][e]) * a; o.p[3][e] = s.p[0][e] + (s.p[3][e] - s.p[0][e]) * b; o.p[1][e] = s.p[1][e] + (s.p[2][e] - s.p[1][e]) * a; o.p[2][e] = s.p[1][e] + (s.p[2][e] - s.p[1][e]) * b; }
            for (int e = 0; e < 2; ++e) { o.u[0][e] = s.u[0][e] + (s.u[3][e] - s.u[0][e]) * a; o.u[3][e] = s.u[0][e] + (s.u[3][e] - s.u[0][e]) * b; o.u[1][e] = s.u[1][e] + (s.u[2][e] - s.u[1][e]) * a; o.u[2][e] = s.u[1][e] + (s.u[2][e] - s.u[1][e]) * b; }
            for (size_t e = 0; e < 4; ++e) { float* const c = o.p[e]; c[2] += .06f; if (land && !tube(o.u[e][0])) c[2] = std::max(c[2], height(c[0], c[1]) + .14f); if (line_) c[2] += .04f; } (line_ ? m : l).q.push_back(o);
        }
    }
    for (Layer* const z : {&l, &m}) std::stable_sort(z->q.begin(), z->q.end(), [](const Square& a, const Square& b) { return a.along < b.along; });
}
void plans_tick(double t)
{
    if (g_plans.empty()) return; const bool on = g_open && R.on && !E.settings && t - g_plan_at < 500; std::vector<Laid> all; g_plan_shown.clear();
    if (!on) { for (Strip& s : g_plans) if (s.state == 2) strip_away(s); }
    else for (size_t i = 0; i < g_plan.size() && all.size() < 200; ++i) { Layer l, m; lay_plan(g_plan[i], l, m); cut_up(l, static_cast<int>(i), all); const size_t n = all.size(); cut_up(m, static_cast<int>(i), all); for (size_t k = n; k < all.size(); ++k) all[k].bright = 1; }
    if (all.size() > g_plans.size()) { std::stable_sort(all.begin(), all.end(), [](const Laid& a, const Laid& b) { return std::hypot(a.at[0] - E.x, a.at[1] - E.y) < std::hypot(b.at[0] - E.x, b.at[1] - E.y); }); all.resize(g_plans.size()); }
    Strip* ordered = nullptr; for (Strip& s : g_plans) { if (s.state == 1) ordered = &s; if (s.state == 3 && t - s.since > kStripWait + 10000) s.state = 0; }
    if (ordered) { Strip& s = *ordered; uint64_t h[2]{}; for (const uint64_t mine : {1ull, 0ull}) { Call c; c.v(s.laid.at[0], s.laid.at[1], s.laid.at[2] + kStripHalf).f(12).u(s.tile.number).u(0).u(mine); if (c.go(kFindIt) && (c.c.returns[0] | c.c.returns[1])) { h[0] = c.c.returns[0]; h[1] = c.c.returns[1]; break; } }
        if (h[0] | h[1]) { s.h[0] = h[0]; s.h[1] = h[1]; s.state = 2; s.has = 0; s.wants = 1; Stood l; l.h[0] = h[0]; l.h[1] = h[1]; it(l).u(1).go(kFreeze); it(l).u(3000).go(kSeenFrom); it(l).u(0).u(0).u(0).go(kSolid); s.bright = -1; it(l).u(0).go(kVisible); ordered = nullptr; if (!on) strip_away(s); }
        else if (t - s.since > kStripWait) { s.state = 3; s.since = t; ordered = nullptr; } }
    if (!on) return;
    std::vector<char> used(g_plans.size()), done(all.size()); std::vector<size_t> who(all.size(), SIZE_MAX);
    for (size_t i = 0; i < all.size(); ++i) for (size_t k = 0; k < g_plans.size(); ++k) if (!used[k] && g_plans[k].state == 2 && g_plans[k].has && g_plans[k].laid.mark == all[i].mark) { used[k] = done[i] = 1; who[i] = k; break; } // laid just so already
    for (size_t i = 0; i < all.size(); ++i) if (!done[i]) { size_t best = SIZE_MAX; float least = 9e9f; for (size_t k = 0; k < g_plans.size(); ++k) if (!used[k] && g_plans[k].state == 2) { const Laid& l = g_plans[k].laid; const float d = l.q.empty() ? 1e6f : flat(l.q[0].p[0], all[i].q[0].p[0]) + (l.bright != all[i].bright ? 1e4f : 0); if (d < least) { least = d; best = k; } } if (best == SIZE_MAX) break; used[best] = 1; who[i] = best; }
    for (size_t i = 0; i < all.size(); ++i) { const size_t k = who[i]; if (k == SIZE_MAX) continue; Strip& s = g_plans[k]; Stood l; l.h[0] = s.h[0]; l.h[1] = s.h[1];
        if (!done[i]) { const uint64_t mark = all[i].mark; if (!s.laid.q.empty() && s.has) { bool fits = true; for (const Square& q : all[i].q) for (const auto& p : q.p) for (int e = 0; e < 3; ++e) fits &= std::fabs(p[e] - s.laid.at[e]) < 92; if (fits) std::memcpy(all[i].at, s.laid.at, 12); } // it stays where it stands as long as it reaches: moved and bent in one go it would jump for a moment
            const bool new_ = !s.has; s.laid = std::move(all[i]); s.laid.mark = mark; if (s.bright != s.laid.bright) { s.bright = s.laid.bright; it(l).u(static_cast<uint64_t>(s.bright ? g_line_alpha : g_plan_alpha)).u(0).go(kAlpha); } std::memcpy(l.t.at, s.laid.at, 12); set_down(l); if (lay_down(s, true)) { if (new_) it(l).u(1).go(kVisible); s.has = 1; static bool told = false; if (!told) { told = true; log("[Sculptor] blueprint: the first piece lies (%zu squares)", s.laid.q.size()); } } else s.has = 0; }
        if (s.has && !s.laid.q.empty() && !s.laid.bright) g_plan_shown.push_back({s.laid.of, s.laid.q.front().along, s.laid.q.back().along + 4}); }
    for (size_t k = 0; k < g_plans.size(); ++k) if (!used[k] && g_plans[k].state == 2 && g_plans[k].has) { Stood l; l.h[0] = g_plans[k].h[0]; l.h[1] = g_plans[k].h[1]; it(l).u(0).go(kVisible); g_plans[k].has = 0; g_plans[k].laid.q.clear(); }
    if (!ordered) for (Strip& s : g_plans) if (s.state == 0) { s.laid = {}; s.laid.at[0] = E.x; s.laid.at[1] = E.y; s.laid.at[2] = std::max(E.z - 30, 0.f); Call c; c.u(s.tile.number).v(s.laid.at[0], s.laid.at[1], s.laid.at[2]).u(0); if (c.go(kMake) && static_cast<uint32_t>(c.c.returns[0])) { s.state = 1; s.since = t; } break; }
}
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
    g_strips_missing = dropped; g_strips_missing.insert(waits.begin(), waits.end()); solids_tick(t); plans_tick(t);
}
// ---- is a spot taken? ----
// A blank piece reaches 96 m to all sides, so for the game no spot near a road was ever free, and a car called by phone never came there. Nobody can bump into these pieces: when the game asks whether something stands at a spot, they do not count.
constexpr uint64_t kTaken = 0x03EA00E0, kWalk = 0x00637630, kWorldHere = 0x0AAD4060, kModelAt = 0x04E929D0, kThingOf = 0x00350170; constexpr uint8_t kTakenStart[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x68, 0x44, 0x89, 0xC6};
using Taken_t = uint8_t (*)(const void*, uint32_t, uint32_t, uint32_t, uint8_t, uint8_t, uint8_t, const uint64_t*); Taken_t g_taken = nullptr; // where; which kinds count: the map's own buildings, cars, people, things, loose ones; dead people not; who is passed over
struct Found { const uint8_t* but; bool any; }; using Walk_t = void (*)(const void*, bool (*)(const uint8_t*, Found*), Found*, uint32_t, void*, uint32_t, uint32_t, uint32_t, uint32_t); Walk_t g_walk = nullptr; const uint8_t* (*g_model_at)(uint32_t) = nullptr; const uint8_t* (*g_thing_of)(const uint64_t*) = nullptr;
bool road_piece(const uint8_t* thing) // by the number of its model
{
    const uint8_t* kind = nullptr; std::memcpy(&kind, thing + 0x20, 8); if (!kind) return false; uint32_t at = 0; std::memcpy(&at, kind + 0x5C, 4); const uint8_t* const model = g_model_at(at); if (!model) return false; uint64_t number = 0; std::memcpy(&number, model + 0x60, 8);
    for (const Strip& s : g_strips) if (s.tile.number == number) return true; for (const Strip& s : g_plans) if (s.tile.number == number) return true; for (const Solid& s : g_solids) if (s.tile.number == number) return true; return false;
}
bool found_there(const uint8_t* thing, Found* f) { if (thing == f->but || road_piece(thing)) return true; f->any = true; return false; } // true: look on
uint8_t taken(const void* where, uint32_t houses, uint32_t cars, uint32_t people, uint8_t things, uint8_t loose, uint8_t no_dead, const uint64_t* but)
{
    const uint8_t r = g_taken(where, houses, cars, people, things, loose, no_dead, but); if (!r || !things || g_strips.empty()) return r; // free, or it is not about things
    if (g_taken(where, houses, cars, people, 0, loose, no_dead, but)) return r;                                                           // a car or somebody stands there
    uint64_t h[2]{}; if (but) std::memcpy(h, but, 16); Found f{h[0] ? g_thing_of(h) : nullptr, false}; g_walk(where, &found_there, &f, 16, reinterpret_cast<void*>(g_base + kWorldHere), 3, 1, loose ? 2u : 0u, 32); return f.any ? r : uint8_t{0};
}
