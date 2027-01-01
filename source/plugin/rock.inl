// rock.inl: rock on steep land, live. Which land is rock and how it looks is the builder's rule (fast\rock.hpp), so nothing changes when a map is saved.
// The builder gives a piece of ground one part more for each kind of rock in it; every part has all points and all triangles, and what it does not show is a point there. So here the border only moves: a triangle goes from one part to the other.
// A piece that has no such part yet (land that was raised a moment ago) shows its rock on the ground's own part, which gets a rock's paint for it (dress.inl), until the map is saved. Where all four grounds matter there is no room for that: the rock is sand in its colour then.
#if __has_include("../builder-rock/fast/rock.hpp")
#include "../builder-rock/fast/rock.hpp" // the version that is being worked on
#include "../builder-rock/fast/shade.hpp"
#else
#include "../builder/fast/rock.hpp"
#include "../builder/fast/shade.hpp"
#endif
#include "dress.inl"
struct Asked { int what = 0, part = 0, look = 0; uint8_t mark = 0; bool own = false, yes = false, counts = false; double often = 1; int layout[4]{}; }; // what a piece asked the game's paints while it was made, and the answer (remembered.inl). what: 0 base_of(), 1 can_wear(), 2 wear(); own: wear() without a base
struct Noted { std::vector<Asked>* l = nullptr; const Part* first = nullptr; }; thread_local Noted g_noted; // the piece that is being made on this core writes them down here
int part_of(const Part& p) { return static_cast<int>(&p - g_noted.first); }
bool ask_base(const Part& p, Base& o) { const bool yes = by_tick([&] { return base_of(p.paint, o); }); if (g_noted.l) { Asked a; a.part = part_of(p); a.yes = yes; if (yes) { a.counts = o.counts; a.often = o.often; std::memcpy(a.layout, o.layout, sizeof a.layout); } g_noted.l->push_back(a); } return yes; }
bool ask_can(const Part& p) { const bool yes = by_tick([&] { return can_wear(p.paint); }); if (g_noted.l) { Asked a; a.what = 1; a.part = part_of(p); a.yes = yes; g_noted.l->push_back(a); } return yes; }
bool ask_wear(const Part& p, int look, const Base* base, uint8_t mark = 0) { const bool yes = by_tick([&] { return wear(p.paint, p.covers, look, base, mark); }); if (g_noted.l) { Asked a; a.what = 2; a.part = part_of(p); a.look = look; a.mark = mark; a.own = !base; a.yes = yes; g_noted.l->push_back(a); } return yes; }
constexpr int kSteepLeast = 20, kSteepMost = 75; constexpr const char* kStone[rock::kKinds] = {"grey", "brown", "sandstone", "slate", "massive", "craggy"}; // as the plan and rock.py name them
constexpr int kFirstStone = 1; // a new map starts with the brown one: warm, and good beside sand and grass
struct Rock { bool on = false; int steep = 42, kind = 1; /* brown, as in a new map */ bool operator==(const Rock& o) const { return on == o.on && (!on || (steep == o.steep && kind == o.kind)); } }; Rock g_rock, g_rock_built; // on: steep land is rock by itself, from so many degrees on. The second: as it is built into the map's pieces
using StoneField = std::array<uint16_t, 64 * 64>; using StoneStroke = std::unordered_map<int64_t, StoneField>; StoneStroke g_stone, g_built_stone; // rock painted by hand, for each metre: which (0 = nothing, 1 and up = this kind, 15 = none here however steep it is), four bits higher which one it has by itself, and eight bits higher how much
struct { bool known = false, ready = false, counts = false; double often = 1, small[2]{.5, .25}; int layout[4]{2, 2, 1, 2}; bool soft = false; shade::Numbers shade{}; bool moved = false; std::vector<uint64_t> bare; /* a map that began with land of its own: rock only where that was changed, and the numbers of its pieces that never show any */ } g_ground_look; // the map's ground: does the light of a point count and how often, how much the pieces for afar show of the pictures' repeats, which layout each of the four grounds reads. known: this ground can have rock. ready: the map names the pictures of the rocks, from its next start on. soft: its land has soft light and dark, by these numbers
float base_at(int x, int y); bool rock_wanted() { return g_rock.on || !g_stone.empty(); }
bool g_rock_loose = false; /* the plan has another rock than what is built, and says nowhere which land had the old one (plans from before 2026-12-31) */ bool same_stone(const StoneField* a, const StoneField* b); void forget_rock(const std::unordered_map<int64_t, Field>& land); // stones.inl
struct Whole // how high the land is at a whole metre, for many places close together. Only for as long as nothing is added to the plan
{
    struct E { int64_t k = 0; bool any = false; const Field *c = nullptr, *f = nullptr; } e[512]; // 8 km of fields side by side, 4 behind each other: a far piece is read row by row
    float operator()(int x, int y) { const int i = down(x), j = down(y); const int64_t k = key(i, j); E& q = e[(i & 127) * 4 + (j & 3)]; if (!q.any || q.k != k) { const auto in = [k](const Fields& m) -> const Field* { const auto a = m.find(k); return a == m.end() ? nullptr : &a->second; }; q = {k, true, in(g_change), in(g_fit)}; } const size_t n = static_cast<size_t>((y & 63) * 64 + (x & 63)); return base_at(x, y) + (q.c ? (*q.c)[n] : 0.f) + (q.f ? (*q.f)[n] : 0.f); }
    float moved(int x, int y) { (*this)(x, y); const E& q = e[(down(x) & 127) * 4 + (down(y) & 3)]; const size_t n = static_cast<size_t>((y & 63) * 64 + (x & 63)); return (q.c ? (*q.c)[n] : 0.f) + (q.f ? (*q.f)[n] : 0.f); } // how much of that is the plan's
};
struct Stones { struct E { int64_t k = 0; bool any = false; const StoneField* s = nullptr; } e[512]; uint16_t operator()(int x, int y) { const int i = down(x), j = down(y); const int64_t k = key(i, j); E& q = e[(i & 127) * 4 + (j & 3)]; if (!q.any || q.k != k) { const auto a = g_stone.find(k); q = {k, true, a == g_stone.end() ? nullptr : &a->second}; } return q.s ? (*q.s)[static_cast<size_t>((y & 63) * 64 + (x & 63))] : uint16_t{0}; } };
int rock_itself(Whole& up, int x, int y, int step, float* rises) // how much rock there is without anybody's painting: 0 to 255
{
    int itself = 0; const int e = rock::reach(step); const float a = up(x + e, y) - up(x - e, y), b = up(x, y + e) - up(x, y - e); if (rises) rises[0] = a, rises[1] = b;
    if (g_rock.on) { static const auto least = [] { std::array<float, 101> o{}; for (int i = 0; i <= 100; ++i) o[static_cast<size_t>(i)] = std::tan((static_cast<float>(i) - rock::kSoft / 2) * .0174532925f); return o; }(); const float l = least[static_cast<size_t>(g_rock.steep)] * 2 * static_cast<float>(e); if (a * a + b * b > l * l * .999f) itself = rock::by_itself(a, b, step, g_rock.steep); } if (itself && g_ground_look.moved) itself = rock::where_moved(itself, up.moved(x, y)); return itself; // most land is flatter by far: no arc tangent for that
}
rock::Shown rock_at(Whole& up, Stones& hand, int x, int y, int step, float* rises) // how much of this place is rock, and which
{
    const int itself = rock_itself(up, x, y, step, rises); const uint16_t h = g_stone.empty() ? uint16_t{0} : hand(x, y); return rock::shown(itself, g_rock.kind, static_cast<uint8_t>(h & 255), static_cast<uint8_t>(h >> 8));
}
void rock_marks(const uint8_t* d, std::vector<Part>& f) // the last six bytes of a piece's name: 'R', how many rocks, and for each its kind and which two grounds it has beside it
{
    uint8_t m[32]; const uint8_t* const name = get<uint8_t*>(d, 0xA8); if (f.size() < 2 || !name || !careful(m, name, 32) || m[26] != 'R' || m[27] + 1u != f.size()) return;
    for (size_t i = 1; i < f.size(); ++i) { f[i].rock = true; if (i < 5 && m[27 + i] & 0x80 && (m[27 + i] >> 4 & 7) < rock::kKinds && (m[27 + i] >> 2 & 3) != (m[27 + i] & 3)) { f[i].kind = f[i].first = m[27 + i] >> 4 & 7; f[i].keep[0] = f[i].first_keep[0] = m[27 + i] >> 2 & 3; f[i].keep[1] = f[i].first_keep[1] = m[27 + i] & 3; } }
}
uint8_t file_mark(const Part& p) { return p.first < 0 ? uint8_t{0} : static_cast<uint8_t>(0x80 | p.first << 4 | p.first_keep[0] << 2 | p.first_keep[1]); } // what the note in the file says of this part
uint32_t* corners_of(Part& p) { return reinterpret_cast<uint32_t*>(p.groups + p.group_bytes); }
bool is_point(uint32_t v) { return (v & 127) == (v >> 7 & 127) && (v & 127) == (v >> 14 & 127); }
bool shut_mouth(const Tile& t, const std::vector<V>& P, const uint16_t* c); // does a tunnel's mouth take this triangle?
uint32_t recoloured(uint32_t light, int is, int as, int much) // a rock without a part of its own is shown with another one's picture, and gets its own colour through the light, as far as that goes
{
    uint32_t o = light & 0xFF000000u; for (int e = 0; e < 3; ++e) { const double v = (light >> 8 * e & 255) / 255., l = v <= .04045 ? v / 12.92 : std::pow((v + .055) / 1.055, 2.4), k = rock::kind_of(is).afar[e] / rock::kind_of(as).afar[e]; o |= static_cast<uint32_t>(rock::as_picture(l * (1 + (k - 1) * much / 255))) << 8 * e; } return o;
}
std::array<int, 4> shares_of(uint32_t w) { const int a = static_cast<int>(w & 255), b = static_cast<int>(w >> 8 & 255), c = static_cast<int>(w >> 16 & 255); return {a, b, c, std::max(0, 255 - a - b - c)}; } // how much a point has of each of the four grounds
constexpr int64_t kNobodyMisses = 3 * 215 * 255; // so little of a ground in a whole piece: three points
bool pair_beside(const uint32_t* mix, const std::vector<rock::Shown>& shown, const std::vector<uint8_t>& of, const std::vector<uint16_t>& c, int kind, int (&keep)[2]) // do these two still fit to the land beside a rock? If not: the two there is most of now, and true
{
    static thread_local std::vector<uint8_t> mine; mine.assign(shown.size(), 0); int64_t much[4]{}; for (size_t t = 0; 3 * t < c.size(); ++t) /* of knows the land round the piece too, c only the piece */ if (of[t] == kind + 1) for (size_t e = 0; e < 3; ++e) { const size_t k = c[3 * t + e]; if (mine[k]) continue; mine[k] = 1; const auto v = shares_of(mix[k]); for (size_t i = 0; i < 4; ++i) much[i] += static_cast<int64_t>(std::max(0, v[i] - 40)) * (255 - shown[k].much); }
    int64_t lost = 0; for (int e = 0; e < 4; ++e) if (e != keep[0] && e != keep[1]) lost += much[e]; if (lost <= kNobodyMisses) return false; int o[4] = {0, 1, 2, 3}; std::stable_sort(o, o + 4, [&](int a, int b) { return much[a] > much[b]; }); const int a = std::min(o[0], o[1]), b = std::max(o[0], o[1]); if (a == keep[0] && b == keep[1]) return false; keep[0] = a; keep[1] = b; return true;
}
int room_for_rock(const uint32_t* mix, const std::vector<rock::Shown>& shown, int* out) // may a rock have two of the four grounds' places (2: out = the two that stay), one (1: out = that one), or none (0)?
{
    int64_t much[4]{}; for (size_t i = 0; i < shown.size(); ++i) { const auto v = shares_of(mix[i]); for (size_t e = 0; e < 4; ++e) much[e] += static_cast<int64_t>(std::max(0, v[e] - 40)) * (255 - shown[i].much); } // a little of another ground everywhere, as "Variation" paints it, does not count
    int o[4] = {0, 1, 2, 3}; std::stable_sort(o, o + 4, [&](int a, int b) { return much[a] > much[b]; }); if (much[o[2]] + much[o[3]] <= kNobodyMisses) { out[0] = std::min(o[0], o[1]); out[1] = std::max(o[0], o[1]); return 2; } if (much[o[3]] > kNobodyMisses) return 0;
    out[0] = o[3]; return 1;
}
int step_of(const Part& p, const Tile& t) { const int side = p.n == kTilePoints || p.n == kFarPoints ? 64 : p.n == kWidePoints ? 128 : p.n == kTwinPoints ? 32 : 0; return side ? std::max(1, static_cast<int>(std::lround(2 * t.half / static_cast<float>(side)))) : 0; } // how many metres its points stand apart. 0: not a piece this knows
// Do the pictures of a piece, as it came out of its file, lie by the builder's present rule? In a map that an older version saved they lie in another way until its next save. A piece of it that is touched stays like that: they have to go on
// in the pieces beside it that are not touched
void know_rules(Part& p, const Tile& t) // asked once, before anything of this is changed
{
    const int step = step_of(p, t); p.ruled = 0; p.laid = p.high = false; if (!g_ground_look.soft || !step || p.near_ < 0 || p.wide < 0 || p.place < 0) return;
    static thread_local std::vector<V> P; unpack(p, p.was_head.data(), p.was_place.data(), P); const shade::Laid rule(g_ground_look.shade, step); const float *const a = reinterpret_cast<const float*>(p.points + p.near_), *const b = reinterpret_cast<const float*>(p.points + p.wide); bool high = true;
    for (size_t i = 0; i < p.n; ++i) { const float up = shade::over_the_bed(t.z + P[i].v[2], -60); high = high && up >= 1; if (i % 7 == 0 && !rule.fits(static_cast<double>(t.x) + P[i].v[0], static_cast<double>(t.y) + P[i].v[1], up, a + 2 * i, b + 2 * i)) return; }
    p.ruled = 1; p.high = high;
}
// Where the pictures of the ground lie: the builder's own rule too (fast\shade.hpp, Laid). Land that was raised a moment ago still has the straight rows of the sea floor it came out of. On land that was and is well above the sea floor there is nothing to do
void lay_over(Part& p, const Tile& t)
{
    if (p.ruled < 0) know_rules(p, t); if (!p.ruled) return; const size_t n = p.n; static thread_local std::vector<V> P; static thread_local std::vector<uint64_t> q; q.resize(n); std::memcpy(q.data(), p.points + p.place, 8 * n); unpack(p, p.points, q.data(), P);
    bool high = true; for (size_t i = 0; i < n && high; ++i) high = shade::over_the_bed(t.z + P[i].v[2], -60) >= 1; if (high && p.high) return; const shade::Laid rule(g_ground_look.shade, step_of(p, t)); const bool kept = !p.was_near.empty(); p.laid = true; p.high = high;
    for (size_t i = 0; i < n; ++i) { float a[2], b[2]; rule.at(static_cast<double>(t.x) + P[i].v[0], static_cast<double>(t.y) + P[i].v[1], shade::over_the_bed(t.z + P[i].v[2], -60), a, b); std::memcpy(p.points + p.near_ + 8 * i, a, 8); std::memcpy(p.points + p.wide + 8 * i, b, 8); if (kept) { std::memcpy(&p.was_near[2 * i], a, 8); std::memcpy(&p.was_wide[2 * i], b, 8); } }
}
// Sand with moss has more of its moss here and less there: the builder's own rule too (patches()). own: what was painted at a place, three shares and how much of it is paint
uint32_t with_moss(uint32_t own, int x, int y, const Part& p, const Tile& t)
{
    uint8_t w[4]; std::memcpy(w, &own, 4); const int step = step_of(p, t); if (!shade::mossy(w) || !g_ground_look.soft || !step) return own; shade::patches(w, shade::moss_at(x, y, step)); std::memcpy(&own, w, 4); return own;
}
// The light of the ground's points: soft light and dark, by the builder's own rule (fast\shade.hpp). Land that was raised a moment ago has the light of the sea floor it came out of, and painted land that of what was there before: both would change their colours at the next Save
void light_over(Part& p, const Tile& t)
{
    if (p.light < 0 || p.was_light.size() != p.n) return; const size_t n = p.n; std::memcpy(p.points + p.light, p.was_light.data(), 4 * n); const int step = step_of(p, t); if (!g_ground_look.soft || !g_ground_look.counts || p.mixed < 0 || !step) return;
    Base base; if (ask_base(p, base) && !base.counts) return; const shade::Numbers& N = g_ground_look.shade; static thread_local std::vector<V> P; static thread_local std::vector<uint64_t> q; q.resize(n); std::memcpy(q.data(), p.points + p.place, 8 * n); unpack(p, p.points, q.data(), P);
    if (p.places.size() != n) { p.places.resize(n); for (size_t i = 0; i < n; ++i) { const shade::Place a = shade::place_of(N, static_cast<double>(t.x) + P[i].v[0], static_cast<double>(t.y) + P[i].v[1], step); p.places[i] = {static_cast<int8_t>(std::lround(127 * a.slow)), static_cast<int8_t>(std::lround(127 * a.quick))}; } }
    static const std::array<float, 4097> picture = [] { std::array<float, 4097> o{}; for (size_t i = 0; i < o.size(); ++i) o[i] = shade::as_picture(static_cast<float>(i) / 4096); return o; }(); const auto as_picture = [](float v) { return picture[static_cast<size_t>(std::clamp(v, 0.f, 1.f) * 4096 + .5f)]; };
    uint8_t* const light = p.points + p.light; const uint8_t* const mix = p.points + p.mixed; for (size_t i = 0; i < n; ++i) shade::light_of(N, {static_cast<float>(p.places[i][0]) / 127, static_cast<float>(p.places[i][1]) / 127, p.ruled > 0 && shade::mossy(mix + 4 * i) ? shade::moss_at(static_cast<double>(t.x) + P[i].v[0], static_cast<double>(t.y) + P[i].v[1], step) : shade::kMossHalf}, shade::over_the_bed(t.z + P[i].v[2], -60), mix + 4 * i, light + 4 * i, as_picture);
}
void rock_over(std::vector<Part>& parts, const Tile& t) // after a piece was bent and painted: its light, and the rock on it
{
    Part& A = parts[0]; lay_over(A, t); light_over(A, t); if (std::binary_search(g_ground_look.bare.begin(), g_ground_look.bare.end(), t.number)) return; bool has = false; for (size_t i = 1; i < parts.size(); ++i) has = has || parts[i].kind >= 0;
    if ((!has && !rock_wanted() && !A.tinted) || !g_ground_look.known || !g_ground_look.ready || A.mixed < 0 || A.light < 0 || A.near_ < 0 || A.wide < 0) return;
    const int step = step_of(A, t); if (!step) return; const size_t n = A.n;
    static thread_local std::vector<V> P; static thread_local std::vector<uint64_t> places; static thread_local std::vector<rock::Shown> shown; static thread_local std::vector<float> rises; places.resize(n); std::memcpy(places.data(), A.points + A.place, 8 * n); unpack(A, A.points, places.data(), P); shown.assign(n, {}); rises.assign(2 * n, 0); int64_t much[rock::kKinds]{}; bool any = false;
    if (rock_wanted()) { Whole up; Stones hand; for (size_t i = 0; i < n; ++i) { shown[i] = rock_at(up, hand, static_cast<int>(std::lround(t.x + P[i].v[0])), static_cast<int>(std::lround(t.y + P[i].v[1])), step, &rises[2 * i]); if (shown[i].much) any = true, much[shown[i].kind] += shown[i].much; } }
    if (!any && !has && !A.tinted) return;
    uint32_t* const light = reinterpret_cast<uint32_t*>(A.points + A.light); uint32_t* const mix = reinterpret_cast<uint32_t*>(A.points + A.mixed); if (!A.was_near.empty()) { std::memcpy(A.points + A.near_, A.was_near.data(), 8 * n); std::memcpy(A.points + A.wide, A.was_wide.data(), 8 * n); } // the ground as it is without rock (bend() has made its mixture, light_over() its light)
    // who shows which rock: a part that was made for it; or a part whose own rock is not there any more; or the ground's own part, which can take one
    Base base; const bool can = ask_base(A, base); int who[rock::kKinds], by[rock::kKinds], ground = -1; for (int q = 0; q < rock::kKinds; ++q) who[q] = -1, by[q] = q; std::stable_sort(by, by + rock::kKinds, [&](int a, int b) { return much[a] > much[b]; }); bool taken[kFormParts + 1]{};
    const auto give = [&](int q, auto fits) { for (size_t k = 1; k < parts.size() && k <= kFormParts && who[q] < 0; ++k) if (!taken[k] && parts[k].first >= 0 && fits(parts[k])) who[q] = static_cast<int>(k), taken[k] = true; };
    for (const int q : by) if (much[q]) give(q, [&](const Part& p) { return p.first == q; }); if (can) { for (const int q : by) if (much[q]) give(q, [&](const Part& p) { return p.kind == q && ask_can(p); }); for (const int q : by) if (much[q]) give(q, [&](const Part& p) { return ask_can(p); }); }
    for (const int q : by) if (much[q] && who[q] < 0 && (ground < 0 || (q == A.kind && 2 * much[ground] < 3 * much[q]))) ground = q; // the one there is most of, but it does not change for a little
    int room[2]{}, how = ground >= 0 && can ? room_for_rock(mix, shown, room) : 0; const int(&layout)[4] = can ? base.layout : g_ground_look.layout; const bool lit = can ? base.counts : g_ground_look.counts; const double often = can ? base.often : g_ground_look.often, small = step < 4 ? 1. : g_ground_look.small[step < 8 ? 0 : 1];
    static thread_local std::vector<uint8_t> of, real; static thread_local std::vector<uint32_t> full; static thread_local std::vector<uint16_t> c; static thread_local std::vector<float> xyz, near_, wide; static thread_local rock::Part q; static thread_local rock::Margin margin; rock::Ground g{}; size_t count = 0;
    if (has || how) { // which corners each triangle has, and what the ground's points know
        const uint32_t groups = get<uint32_t>(A.groups, 0) & 0x7FFFFFFF, refs_n = get<uint32_t>(A.groups, 8); count = get<uint32_t>(A.groups, 4); const uint16_t* const refs = reinterpret_cast<const uint16_t*>(corners_of(A) + count); full.resize(count); c.assign(3 * count, 0); bool good = true;
        for (Part& p : parts) { if (p.was_corners.empty()) p.was_corners.assign(corners_of(p), corners_of(p) + get<uint32_t>(p.groups, 4)); good = good && p.was_corners.size() == count && p.n == A.n; }
        for (size_t i = 0; i < count && good; ++i) { full[i] = A.was_corners[i]; for (size_t k = 1; k < parts.size() && is_point(full[i]); ++k) full[i] = parts[k].was_corners[i]; const uint32_t v = full[i] >> 21; good = v < groups; if (!good) break; const uint32_t first = get<uint32_t>(A.groups + 12 + 16ull * v, 4) & 0xFFFF; for (int e = 0; e < 3 && good; ++e) { const uint32_t r = first + (full[i] >> 7 * e & 127); good = r < refs_n && refs[r] < n; if (good) c[3 * i + static_cast<size_t>(e)] = refs[r]; } }
        if (!good) { how = 0; if (has) { if (A.paint) ask_wear(A, kOwnLook, nullptr); A.tinted = false; A.kind = -1; return; } }
    }
    if (how) { real.assign(n, 0); for (size_t i = 0; i < n; ++i) if (shown[i].much && who[shown[i].kind] < 0 && shown[i].kind != ground) { real[i] = static_cast<uint8_t>(shown[i].kind + 1); shown[i].kind = static_cast<uint8_t>(ground); } } // one more rock than there is room for
    if (has || how) {
        xyz.resize(3 * n); for (size_t i = 0; i < n; ++i) { std::memcpy(&xyz[3 * i], P[i].v, 12); xyz[3 * i + 2] += t.z; } /* the pictures count from the sea, wherever the piece hangs */ near_.resize(2 * n); wide.resize(2 * n); std::memcpy(near_.data(), A.points + A.near_, 8 * n); std::memcpy(wide.data(), A.points + A.wide, 8 * n);
        g = {static_cast<int>(n), xyz.data(), t.x, t.y, step, {light, mix, near_.data(), wide.data()}, shown.data(), rises.data(), static_cast<int>(count), c.data()};
        if (any) { Whole up; Stones hand; g = margin.round(g, rock::steps_round(step), [&](int e, int n_) { return up(e, n_); }, [&](int e, int n_, float* r) { rock::Shown s = rock_at(up, hand, e, n_, step, r); if (how && s.much && who[s.kind] < 0 && s.kind != ground) s.kind = static_cast<uint8_t>(ground); return s; }); } // some of the land round it, as the builder takes it
        of.assign(static_cast<size_t>(g.triangles), 0); if (any) rock::sort_out(g, of.data());
    }
    const auto lists = [&](Part& p) { std::memcpy(p.points + p.light, q.light.data(), 4 * n); std::memcpy(p.points + p.mixed, q.mix.data(), 4 * n); std::memcpy(p.points + p.near_, q.near_.data(), 8 * n); std::memcpy(p.points + p.wide, q.wide.data(), 8 * n); };
    if (has) { // the triangles go where they belong
        const bool mouth = gate_near(t.x, t.y, t.half); static thread_local std::vector<uint8_t> open; open.assign(count, 0); if (mouth) for (size_t i = 0; i < count; ++i) open[i] = shut_mouth(t, P, &c[3 * i]);
        for (size_t k = 0; k < parts.size(); ++k) {
            Part& p = parts[k]; if (k && p.kind < 0) continue; int mine = -1; for (int v = 0; v < rock::kKinds; ++v) if (k && who[v] == static_cast<int>(k)) mine = v;
            uint32_t* const w = corners_of(p); for (size_t i = 0; i < count; ++i) { const int to = of[i] ? std::max(0, who[of[i] - 1]) : 0; w[i] = to == static_cast<int>(k) && !open[i] ? full[i] : rock::hidden(full[i]); } p.holed = true; if (!k || mine < 0) continue;
            p.kind = q.kind = mine; q.set = mine == p.first; q.keep[0] = p.first_keep[0]; q.keep[1] = p.first_keep[1]; const bool other = q.set && can && ask_can(p) && pair_beside(mix, shown, of, c, mine, q.keep); for (int e = 0, m = 0; e < 4; ++e) if (e != q.keep[0] && e != q.keep[1]) q.rocks[m++] = e;
            rock::fill(g, of.data(), layout, lit, small, q); lists(p); p.keep[0] = q.keep[0]; p.keep[1] = q.keep[1]; if (p.paint) { const int look_ = q.set && !other ? kOwnLook : look_of_two(mine, q.keep[0], q.keep[1]); ask_wear(p, look_, &base, file_mark(p)); }
        }
    }
    A.tinted = ground >= 0; A.kind = ground; if (ground < 0) { if (A.paint) ask_wear(A, kOwnLook, nullptr); return; } A.repaint = true; // its mixture is made anew the next time
    if (how && ask_wear(A, how == 2 ? look_of_two(ground, room[0], room[1]) : look_of_one(ground, room[0]), &base)) { // the ground's own part shows this rock too
        if (A.was_near.empty()) A.was_near = near_, A.was_wide = wide; q.kind = ground; for (size_t i = 0; i < of.size(); ++i) of[i] = !of[i] || who[of[i] - 1] < 0 ? (how == 2 || of[i] ? static_cast<uint8_t>(ground + 1) : uint8_t{0}) : uint8_t{0}; // two layouts change their way behind each other, so all of its triangles must know of it
        if (how == 2) { q.set = true; q.keep[0] = room[0]; q.keep[1] = room[1]; for (int e = 0, m = 0; e < 4; ++e) if (e != room[0] && e != room[1]) q.rocks[m++] = e; rock::fill(g, of.data(), layout, lit, small, q); } else rock::fill_alone(g, of.data(), room[0], lit, small, q);
        lists(A); for (size_t i = 0; i < n; ++i) if (real[i]) light[i] = recoloured(light[i], real[i] - 1, ground, shown[i].much); return;
    }
    // sand in the colour of the rock. Where the light of a point does not count, golden sand gets a paint where it does
    if (how) for (size_t i = 0; i < n; ++i) if (real[i]) shown[i].kind = static_cast<uint8_t>(real[i] - 1); bool counts = can ? base.counts : g_ground_look.counts; if (can && ask_wear(A, counts ? kOwnLook : kSandLook, &base) && !counts) { counts = true; for (size_t i = 0; i < n; ++i) light[i] |= 0x00FFFFFFu; }
    for (size_t i = 0; i < n; ++i) if (shown[i].much && who[shown[i].kind] < 0) rock::from_afar(shown[i], t.x + P[i].v[0], t.y + P[i].v[1], t.z + P[i].v[2], often, counts, &light[i], &mix[i]);
}
