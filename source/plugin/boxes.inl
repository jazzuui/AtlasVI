// boxes.inl: high land shows whole and fine. Everything that stands in the game's world has a box in lists of the game; what lies beside the picture with its box is not drawn, and a piece whose box is far away is not even read in.
// The boxes of our ground reach 512 m up. Of a mountain that is higher whole pieces were missing as soon as one looked at it from the side, up to the next start (a build gives such pieces boxes that fit, but the lists are only read when a map starts);
// and how far away a piece is, the game measures from sea level, so on a high mountain one saw only the coarse pieces. Seen in the runs ngt2 and box1, 2026-12-31.
// So all of it is made to fit in the running game, where it lies, for every piece that stands there, again and again, for the game makes them anew all the time.
//
// The game's world is made of groups. A table holds them all; a group has up to six bags of things, and a bag keeps what it knows of its things in long lists, one per number: the thing, from how far it is seen (metres, with marks above), the middle of its box,
// half its size, the radius of a ball round it, the way to the place its distance is measured from (where its bigger, coarser version stands) and the ball round that one.
constexpr uint64_t kSceneGroups = 0x077AEB58, kSceneCount = 0x077AEB60; // the table and how many there are (16 bits)
constexpr uint64_t kPlaceBoxes = 0x0A024230 + 0xC8;                     // from where the lists of what stands where are wanted: long lists too, by the place of the list
constexpr uint32_t kPlaceList = 0x49;                                   // the kind of such a list
constexpr float kBoxUsual = 440, kBoxEnd = 512, kBoxRoom = 150, kBoxTop = kWorldTopWill - 10; // higher land needs boxes of its own; how far the usual ones reach up and down; so much land may be added before a box is made anew
struct HighLow { float lo = 1e9f, hi = -1e9f; void add(const HighLow& o) { lo = std::min(lo, o.lo); hi = std::max(hi, o.hi); } float mid() const { return (lo + hi) / 2; } float half() const { return (hi - lo) / 2; } };
HighLow box_round(const HighLow& land) { return {std::max(-kBoxEnd, land.lo - kBoxRoom), std::min(kBoxTop, land.hi + kBoxRoom)}; } // the builder has the same rule (tall.py)
struct Bag { const uint8_t* const* things; uint32_t* seen; float *mid[3], *half[3], *ball, *up[3], *up_ball; uint32_t n; };
bool bag_open(const uint8_t* bag, Bag& o) // false: empty, or its things are kept another way
{
    if (!bag || !(bag[0x28] & 1)) return false; o.n = get<uint16_t>(bag, 0x4C); if (!o.n) return false; const uint8_t* const s = bag + 0x50; bool good = true; const auto list = [&](auto*& p, size_t where) { std::memcpy(&p, s + where, 8); good = good && p; };
    list(o.things, 0); list(o.seen, 0x20); for (size_t i = 0; i < 3; ++i) { list(o.mid[i], 0x38 + 8 * i); list(o.half[i], 0x50 + 8 * i); list(o.up[i], 0x70 + 8 * i); } list(o.ball, 0x68); list(o.up_ball, 0x88); return good;
}
template <class F> void each_bag(F f)
{
    const uint8_t* const* const all = at<const uint8_t* const*>(kSceneGroups); const uint32_t n = at<uint16_t>(kSceneCount); if (!all) return; static constexpr int where[3][7] = {{0x40, 0x48, 0x50, 0x58, 0x60, 0x68, 0}, {0x80, 0x88, 0}, {0x40, 0}};
    for (uint32_t i = 0; i < n; ++i) { const uint8_t* const g = all[i]; if (!g || g[0x30] > 2) continue; for (const int* w = where[g[0x30]]; *w; ++w) { Bag b; if (bag_open(get<const uint8_t*>(g, static_cast<size_t>(*w)), b)) f(b); } }
}
struct Was { float mid, half, ball, up, up_ball; uint16_t seen; }; // a piece as the game had it
struct PlaceBox { uint64_t number = 0; float v[12]{}; uint32_t slot = UINT32_MAX; bool asked = false, other = false, back = false; float low = 0, high = 0; }; // a line P of the map's heights.txt: the box from which the list is wanted, the box of what it holds. slot: its place in the game; other: low, high count instead of the line's own; back: the line's own shall come back
struct {
    struct Land { HighLow s; const std::vector<uint32_t>* pieces; }; bool on = false; std::unordered_map<int64_t, Land> fields; std::unordered_map<uint64_t, HighLow> pieces; std::unordered_map<uint64_t, Was> was; std::vector<PlaceBox> lists; // high fields; the pieces that have such fields, by place and size; what was changed, as it was
    bool read = false, changed = false, lists_next = false; size_t bucket = 0, many = 0; double looked = -1e9, lists_at = -1e9; int faults = 0; uint32_t put = 0, moved = 0;
    std::vector<std::vector<std::array<float, 8>>> right; // how each thing of each bag stood when it was last right: nothing to do as long as it still does
} High;
uint64_t spot(float x, float y, float half) { const auto q = [](float v) { return static_cast<uint64_t>(std::lround(v * 2) + (1 << 23)) & 0xFFFFFF; }; return q(x) << 40 | q(y) << 16 | (static_cast<uint64_t>(std::lround(half)) & 0xFFFF); }
HighLow land_of(int64_t k, const Field& f) // the lowest and the highest place of a field. Every fourth row is enough, the boxes have room
{
    if (g_isle.heights) { const int x0 = static_cast<int>(k >> 32) * 64, y0 = static_cast<int32_t>(static_cast<uint32_t>(k)) * 64; HighLow s; for (int y = 0; y < 64; y += y == 60 ? 3 : 4) for (int x = 0; x < 64; ++x) { const float z = base_at(x0 + x, y0 + y) + f[static_cast<size_t>(y * 64 + x)]; s.lo = std::min(s.lo, z); s.hi = std::max(s.hi, z); } return s; }
    __m128 lo = _mm_set1_ps(1e9f), hi = _mm_set1_ps(-1e9f); for (size_t y = 0; y < 64; y += y == 60 ? 3 : 4) for (size_t x = 0; x < 64; x += 4) { const __m128 v = _mm_loadu_ps(f.data() + y * 64 + x); lo = _mm_min_ps(lo, v); hi = _mm_max_ps(hi, v); }
    float a[4], b[4]; _mm_storeu_ps(a, lo); _mm_storeu_ps(b, hi); return {std::min({a[0], a[1], a[2], a[3]}) + g_isle.floor, std::max({b[0], b[1], b[2], b[3]}) + g_isle.floor};
}
void box_field(int64_t k, const Field& f)
{
    const HighLow s = land_of(k, f); const auto was = High.fields.find(k); if (!(s.hi > kBoxUsual)) { if (was != High.fields.end()) { High.fields.erase(was); High.changed = true; } return; }
    if (was == High.fields.end()) { const auto l = g_near.find(k); High.fields.emplace(k, decltype(High)::Land{s, l == g_near.end() ? nullptr : &l->second}); High.changed = true; } else if (std::fabs(was->second.s.hi - s.hi) > 15 || std::fabs(was->second.s.lo - s.lo) > 15) { was->second.s = s; High.changed = true; }
}
void box_look() // which land is high: what a tool has just changed at once, all the rest a little in every tick
{
    size_t n = 0; for (; !g_box_news.empty() && n < 60; ++n) { const uint32_t i_ = g_box_news.back(); g_box_news.pop_back(); if (i_ >= g_tiles.size()) continue; if (i_ < g_box_new.size()) g_box_new[i_] = 0; const Tile& t = g_tiles[i_]; for (int j = down(static_cast<int>(std::floor(t.y - t.half + 1))); j <= down(static_cast<int>(std::floor(t.y + t.half - 1))); ++j) for (int i = down(static_cast<int>(std::floor(t.x - t.half + 1))); i <= down(static_cast<int>(std::floor(t.x + t.half - 1))); ++i) if (const auto f = g_change.find(key(i, j)); f != g_change.end()) box_field(f->first, f->second); else if (High.fields.erase(key(i, j))) High.changed = true; }
    const size_t all = g_change.bucket_count(); int left = g_change.size() > High.many + 500 ? 240 : 16; if (g_isle.heights) left /= 8; // a map that was just opened: soon
    for (size_t seen = 0; seen < 4096 && left > 0; ++seen) {
        if (High.bucket >= all) { High.bucket = 0; High.many = g_change.size(); for (auto i = High.fields.begin(); i != High.fields.end();) if (g_change.count(i->first)) ++i; else { i = High.fields.erase(i); High.changed = true; } break; }
        for (auto i = g_change.begin(High.bucket); i != g_change.end(High.bucket); ++i, --left) box_field(i->first, i->second); ++High.bucket;
    }
}
void box_pieces() // which pieces have high land, and from where to where it goes
{
    struct Sum { HighLow s; uint32_t n = 0; }; static std::vector<Sum> of; static std::vector<uint32_t> some; some.clear(); if (of.size() != g_tiles.size()) of.assign(g_tiles.size(), {}); for (const auto& [k, f] : High.fields) if (f.pieces) for (const uint32_t t : *f.pieces) { Sum& q = of[t]; if (!q.n) some.push_back(t); q.s.add(f.s); ++q.n; }
    High.right.clear(); High.pieces.clear(); High.pieces.reserve(some.size()); for (const uint32_t t : some) { Sum q = of[t]; of[t] = {}; const Tile& p = g_tiles[t]; const float side = std::max(1.f, 2 * p.half / 64); if (static_cast<float>(q.n) + .5f < side * side) q.s.lo = std::min(q.s.lo, std::min(g_isle.floor, 0.f)); /* the rest of it is lower */ High.pieces[spot(p.x, p.y, p.half)].add(q.s); }
}
void boxes_put() // for the pieces that stand there now
{
    const auto none = High.pieces.end(); size_t which = 0; each_bag([&](const Bag& b) {
        if (High.right.size() <= which) High.right.resize(which + 1); auto& right = High.right[which++]; right.resize(b.n, {NAN});
        for (uint32_t k = 0; k < b.n; ++k) {
            const auto now_ = [&] { return std::array<float, 8>{b.mid[0][k], b.mid[1][k], b.mid[2][k], b.half[0][k], b.half[2][k], b.up[2][k], b.up_ball[k], std::bit_cast<float>(b.seen[k] & 0x3FFFFFFF)}; }; if (right[k] == now_()) continue;
            struct Done { decltype(now_)& f; std::array<float, 8>& to; ~Done() { to = f(); } } const done_{now_, right[k]};
            const float h = b.half[0][k]; if (!(h >= 32 && h <= 4096) || h != b.half[1][k] || (static_cast<uint32_t>(h) & (static_cast<uint32_t>(h) - 1)) != 0 || h != std::floor(h)) continue; // our ground is made of squares of 64 to 8,192 m
            const float x = b.mid[0][k], y = b.mid[1][k], ox = b.up[0][k], oy = b.up[1][k]; if (!(std::fabs(x) < 4e5f && std::fabs(y) < 4e5f && std::fabs(ox) < 9000 && std::fabs(oy) < 9000)) continue; const uint64_t place = spot(x, y, h); const auto own = High.pieces.find(place); auto up = none; float side = h;
            if (ox == 0 && oy == 0) up = own; else for (const float q : {2.f, 4.f, 8.f}) if (up == none) { up = High.pieces.find(spot(x + ox, y + oy, h * q)); side = h * q; }
            const uint64_t name = place ^ static_cast<uint64_t>(b.seen[k] >> 16) * 0x9E3779B97F4A7C15ull; auto was = High.was.find(name); const auto set = [&](float mid, float half, float ball, float from, float up_ball, uint32_t seen) {
                const auto differs = [](float p, float q) { return std::fabs(p - q) > .02f; }; if (!differs(b.mid[2][k], mid) && !differs(b.half[2][k], half) && !differs(b.up[2][k], from - mid) && !differs(b.up_ball[k], up_ball) && (b.seen[k] & 0xFFFF) == seen) return;
                b.mid[2][k] = mid; b.half[2][k] = half; b.ball[k] = ball; b.up[2][k] = from - mid; b.up_ball[k] = up_ball; b.seen[k] = (b.seen[k] & 0xFFFF0000) | seen; ++High.put; };
            if (own == none && up == none) { if (was != High.was.end()) { const Was w = was->second; High.was.erase(was); set(w.mid, w.half, w.ball, w.mid + w.up, w.up_ball, w.seen); } continue; }
            if (was == High.was.end()) was = High.was.emplace(name, Was{b.mid[2][k], b.half[2][k], b.ball[k], b.up[2][k], b.up_ball[k], static_cast<uint16_t>(b.seen[k])}).first;
            const Was& w = was->second; HighLow mine{w.mid - w.half, w.mid + w.half}; float ball = w.ball, from = w.mid + w.up, up_ball = w.up_ball; uint32_t seen = w.seen; if (own != none) { mine = box_round(own->second); ball = std::sqrt(2 * h * h + mine.half() * mine.half()); }
            if (up != none) { const HighLow big = box_round(up->second); from = up->second.mid(); up_ball = std::sqrt(2 * side * side + big.half() * big.half()); seen = std::min(65000u, seen + static_cast<uint32_t>(up->second.half())); } // the place to measure from is one for all that have the same bigger version, and may be half its height off: so much further one sees them
            set(mine.mid(), mine.half(), ball, from, up_ball, seen);
        }
    });
}
void read_place_boxes()
{
    High.read = true; std::string j; const size_t e = g_isle.built.find_last_of(L'\\'); if (e == std::wstring::npos || !read_all(g_isle.built.substr(0, e) + L"\\heights.txt", j)) return;
    for (size_t i = 0; i < j.size();) { size_t end = j.find('\n', i); if (end == j.npos) end = j.size(); if (end - i > 40 && end - i < 400 && j[i] == 'P' && j[i + 1] == ' ') { const std::string l = j.substr(i + 2, end - i - 2); char* p = nullptr; PlaceBox b; b.number = std::strtoull(l.c_str(), &p, 16); bool good = p == l.c_str() + 16; for (int k = 0; good && k < 12; ++k) { char* q = nullptr; b.v[k] = std::strtof(p, &q); good = q != p && std::isfinite(b.v[k]); p = q; } if (good && b.v[8] > -2000 && b.v[11] - b.v[8] > 300 && b.v[9] - b.v[6] > 60 && b.v[10] - b.v[7] > 60) High.lists.push_back(b); /* the lists of the ground; what nobody needs lies 3 km under the sea */ } i = end + 1; }
}
uint32_t short_name(uint64_t number) { char s[24]; std::snprintf(s, sizeof s, "hash_%016llx", static_cast<unsigned long long>(number)); uint32_t h = 0; for (const char* p = s; *p; ++p) { h += static_cast<uint8_t>(*p); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); }
void place_box(const float* v, float low, float high, float* middle, float& reach, uint32_t* size) // where a list is wanted from, as the game works it out of its line, for land from low to high
{
    float most = 0, was = 0; for (int k = 0; k < 3; ++k) { const float a = k == 2 ? low : v[6 + k], b = k == 2 ? high : v[9 + k]; middle[k] = (a + b) / 2; most = std::max(most, (b - a) / 2); was = std::max(was, (v[9 + k] - v[6 + k]) / 2); size[k] = static_cast<uint32_t>((b - a) / 2 + 1.5f) << 16; }
    const float half = most + std::max(0.f, (v[3] - v[0]) / 2 - was); reach = (half + 50) * (half + 50);
}
void boxes_lists() // which lists hold high pieces: they are wanted from up there too
{
    if (!High.read) read_place_boxes(); if (High.lists.empty()) return;
    struct Sum { HighLow s; uint32_t n = 0; }; std::unordered_map<int64_t, Sum> squares; for (const auto& [k, f] : High.fields) { Sum& q = squares[key(static_cast<int>(k >> 32) >> 3, static_cast<int32_t>(static_cast<uint32_t>(k)) >> 3)]; q.s.add(f.s); ++q.n; } // of 512 m
    for (PlaceBox& l : High.lists) {
        Sum sum; for (const auto& [k, q] : squares) { const float x = static_cast<float>(static_cast<int>(k >> 32) * 512), y = static_cast<float>(static_cast<int32_t>(static_cast<uint32_t>(k)) * 512); if (x + 512 > l.v[6] + 1 && x < l.v[9] - 1 && y + 512 > l.v[7] + 1 && y < l.v[10] - 1) { sum.s.add(q.s); sum.n += q.n; } }
        const bool other = sum.n != 0; if (l.other && !other) l.back = true; l.other = other; if (!other) continue;
        const HighLow b = box_round(sum.s); l.high = b.hi; l.low = static_cast<float>(sum.n) * 4096 + 1 > (l.v[9] - l.v[6]) * (l.v[10] - l.v[7]) ? b.lo : -kBoxEnd;
    }
    High.lists_at = -1e9;
}
void lists_put() // what the game has of them is looked at now and then: a list that was exchanged comes with its old box
{
    uint8_t* const s = &at<uint8_t>(kPlaceBoxes); if (s[0x24]) return; // the sizes are kept another way: not the game this knows
    float *const mx = get<float*>(s, 0x50), *const my = get<float*>(s, 0x60), *const mz = get<float*>(s, 0x70), *const reach = get<float*>(s, 0x80); uint32_t* const sizes = get<uint32_t*>(s, 0x40); if (!mx || !my || !mz || !reach || !sizes) return;
    for (PlaceBox& l : High.lists) {
        if (!l.other && !l.back) continue; if (!l.asked) { l.asked = true; Tile t{}; t.number = l.number; t.name = short_name(l.number); t.kind = kPlaceList; l.slot = slot_of(t); } if (l.slot == UINT32_MAX || reach[l.slot] < 0) continue; // unknown; just being exchanged
        float middle[3], far_ = 0; uint32_t size[3]; place_box(l.v, l.other ? l.low : l.v[8], l.other ? l.high : l.v[11], middle, far_, size); if (std::fabs(mx[l.slot] - middle[0]) > 2 || std::fabs(my[l.slot] - middle[1]) > 2) continue; // not the list this line speaks of
        l.back = false; uint32_t& high_ = sizes[3ull * l.slot + 2]; if (std::fabs(mz[l.slot] - middle[2]) < .01f && high_ == size[2] && std::fabs(reach[l.slot] - far_) <= far_ * 1e-5f) continue; mz[l.slot] = middle[2]; high_ = size[2]; reach[l.slot] = far_; ++High.moved;
    }
}
void boxes_work()
{
    box_look(); const double t = now(); if (High.lists_next) { High.lists_next = false; boxes_lists(); } else if (High.changed && t - High.looked > 120) { const bool first = High.pieces.empty(); High.changed = false; High.looked = t; High.lists_next = true; box_pieces(); static bool told = false; if (first && !High.pieces.empty() && !told) { told = true; log("[Sculptor] high land: %zu fields and %zu pieces get boxes that fit", High.fields.size(), High.pieces.size()); } }
    if (!High.lists.empty() && t - High.lists_at > 250) { High.lists_at = t; lists_put(); }
    if (!High.pieces.empty() || !High.was.empty()) boxes_put();
}
#ifdef ATLASVI_TRY
void boxes_order(bool on) // a test game: all as it was, or as it should be
{
    __try { if (!on) { High.fields.clear(); box_pieces(); boxes_lists(); lists_put(); boxes_put(); } } __except (EXCEPTION_EXECUTE_HANDLER) {} High.many = High.bucket = 0; High.on = on;
    log("[Sculptor] boxes of high land %s: %zu fields, %zu pieces, %zu changed, %zu lists; %u times a piece, %u times a list; %d faults", on ? "on" : "off", High.fields.size(), High.pieces.size(), High.was.size(), High.lists.size(), High.put, High.moved, High.faults);
}
#endif
void boxes_tick()
{
    if (!High.on || !g_isle.ok) return; __try { boxes_work(); } __except (EXCEPTION_EXECUTE_HANDLER) { if (++High.faults >= 3) High.on = false; log("[Sculptor] A FAULT while the boxes of high land were made to fit%s", High.on ? "" : ": it stays off"); }
}
