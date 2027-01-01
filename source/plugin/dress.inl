// dress.inl: another paint on a piece of ground that is loaded. A piece's paint says which pictures its four grounds have and how these are laid on. The game can change that while it runs, and here it is done with the game's own functions, the way the game does it.
// So land that has just become steep is real rock at once, although its piece has no part for rock yet (rock.inl). What a look changes stands in <world>\ground\rocks.bin. The builder writes that file (rock.py, looks), so nothing looks different when the map is saved.
constexpr size_t kNumbers = 184, kNumbersA = 28, kWays = 23; constexpr int kLooks = 10; // settings of a paint, how many of them lie in its first block, and how many pictures it may name; looks a rock has: two of the four grounds are the rock, or one
struct RockLook { float number[kNumbers]; uint64_t picture[kWays]; }; // not a number, or 0: that stays as the piece has it
std::vector<RockLook> g_looks; float g_wall_size = 144; // first for ground whose points' light does not count, then for ground where it does: golden sand that takes the light of its points, and all looks of all rocks. wall size: so many square metres a rock's picture covers: by that the game picks how fine a picture it loads
bool read_all(const std::wstring& p, std::string& out);
bool read_looks(const std::wstring& f)
{
    g_looks.clear(); std::string b; if (!read_all(f, b) || b.size() < 28 || b.compare(0, 4, "ATRK") != 0) return false; uint32_t h[5]; std::memcpy(h, b.data() + 4, 20); const size_t n = 2 * (1 + static_cast<size_t>(rock::kKinds) * kLooks);
    if (h[0] != 1 || h[1] != static_cast<uint32_t>(rock::kKinds) || h[2] != static_cast<uint32_t>(kLooks) || h[3] != kNumbers || h[4] != kWays || b.size() != 28 + n * (4 * kNumbers + 8 * kWays)) return false; std::memcpy(&g_wall_size, b.data() + 24, 4);
    g_looks.resize(n); for (size_t i = 0; i < n; ++i) { const char* const q = b.data() + 28 + i * (4 * kNumbers + 8 * kWays); std::memcpy(g_looks[i].number, q, 4 * kNumbers); std::memcpy(g_looks[i].picture, q + 4 * kNumbers, 8 * kWays); } return true;
}
constexpr int kSandLook = -2, kOwnLook = -1; // golden sand that takes the light of its points; the piece's own
int look_of_two(int kind, int keep0, int keep1) { static constexpr int at_[4][4] = {{0, 0, 1, 2}, {0, 0, 3, 4}, {1, 3, 0, 5}, {2, 4, 5, 0}}; return kind * kLooks + at_[keep0][keep1]; } // these two grounds stay, the other two are this rock
int look_of_one(int kind, int ground) { return kind * kLooks + 6 + ground; } // only this ground is the rock
const RockLook* look_at(int look, bool counts) { const size_t i = (counts ? g_looks.size() / 2 : 0) + (look == kSandLook ? 0 : 1 + static_cast<size_t>(look)); return look == kOwnLook || i >= g_looks.size() ? nullptr : &g_looks[i]; }

// the game's own functions for it
struct Paints {
    uint8_t* (*of)(uint64_t number) = nullptr; // where the game keeps the count and the place of a picture; 0: it has no such picture
    uint64_t (*use)(void* picture, uint32_t n) = nullptr; uint64_t (*leave)(void* picture, uint32_t n) = nullptr; // a paint more names it, or one less
    uint64_t (*show)(void* paint, uint64_t place) = nullptr; // a paint names another picture at this place now
    uint64_t (*set)(void* paint, uint8_t which, const void* v, uint64_t bytes) = nullptr; // one of its settings, counted from 1
    bool good = false;
} g_paints;
constexpr uint32_t kOneUse = 0x20; constexpr uint64_t kIsPicture = 1ull << 63;
struct Start { uint64_t at_; uint8_t first[8], later[8]; }; // how these functions begin, and how they go on 16 bytes later: a port may have put a way of its own over the first bytes
constexpr Start kPaintStarts[5] = {
    {0x04F66AC0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54}, {0x33, 0x04, 0x00, 0x0F, 0x84, 0xB9, 0x00, 0x00}}, {0x000E9BE0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57}, {0x48, 0x8D, 0x0D, 0x49, 0x3C, 0xB5, 0x09, 0x89}},
    {0x00108700, {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20, 0x48}, {0x09, 0x89, 0xD3, 0x89, 0xF8, 0x25, 0xF8, 0x01}}, {0x04F669B0, {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57}, {0x30, 0x48, 0x85, 0xC0, 0x74, 0x6A, 0x48, 0x89}},
    {0x04F96890, {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54}, {0xD2, 0x0F, 0x84, 0x85, 0x00, 0x00, 0x00, 0x48}}};
bool find_paints()
{
    for (const Start& s : kPaintStarts) { uint8_t b[24]; if (!careful(b, reinterpret_cast<const void*>(g_base + s.at_), sizeof b) || (std::memcmp(b, s.first, 8) != 0 && std::memcmp(b + 16, s.later, 8) != 0)) return false; }
    const auto f = [](int i) { return g_base + kPaintStarts[i].at_; }; g_paints = {reinterpret_cast<decltype(g_paints.of)>(f(0)), reinterpret_cast<decltype(g_paints.use)>(f(1)), reinterpret_cast<decltype(g_paints.leave)>(f(2)), reinterpret_cast<decltype(g_paints.show)>(f(3)), reinterpret_cast<decltype(g_paints.set)>(f(4)), true}; return true;
}

// ---- how the game has laid out a paint ----
struct Setting { uint8_t which, block; uint16_t at_, bytes; }; // a setting: its number in the game, in which of the two blocks it lies and where, and how long it is
struct { const uint8_t* shader = nullptr; uint32_t places = 0; std::vector<Setting> settings; } g_form_of_paint; // all pieces of the ground have the same
bool learn_paint(const uint8_t* m)
{
    static constexpr uint8_t bytes_of[15] = {4, 4, 8, 12, 16, 4, 8, 12, 16, 4, 8, 12, 16, 64, 64}; auto& f = g_form_of_paint; const uint8_t *p = nullptr, *s = nullptr, *list = nullptr, *table = nullptr; uint8_t places = 0; uint16_t skip = 0;
    if (!careful(&p, m, 8) || !p || !careful(&s, p, 8) || !s) return false; if (s == f.shader) return !f.settings.empty(); f = {s, 0, {}};
    if (!careful(&places, p + 0xCFD, 1) || !places || places > kWays || !careful(&table, p + 0xC88, 8) || !table || !careful(&skip, table, 2) || !careful(&list, s + 0x50, 8) || !list) return false; f.places = places;
    std::array<bool, kNumbers> known{}; size_t much = 0; std::vector<Setting> o;
    for (uint32_t i = 0; i < 255 && much < kNumbers; ++i) {
        uint8_t e[16], c[24]; if (!careful(e, list + 16ull * i, 16)) break; if (e[12] != 3) continue; /* a picture */ const uint32_t block = get<uint16_t>(e, 8); if (block > 1) break;
        if (!careful(c, table + 24ull * skip + 24ull * get<uint16_t>(e, 10), 24) || c[8] >= sizeof bytes_of) break; const uint32_t bytes = bytes_of[c[8]] * std::max<uint32_t>(1, get<uint16_t>(c, 10)), at_ = get<uint16_t>(c, 12); if (at_ & 3 || at_ + bytes > 4 * (block ? kNumbers - kNumbersA : kNumbersA)) break;
        const size_t first = (block ? kNumbersA : 0) + at_ / 4; bool again = false; for (size_t k = 0; k < bytes / 4; ++k) { again = again || known[first + k]; } if (again) break; for (size_t k = 0; k < bytes / 4; ++k) known[first + k] = true, ++much; o.push_back({static_cast<uint8_t>(i + 1), static_cast<uint8_t>(block), static_cast<uint16_t>(at_), static_cast<uint16_t>(bytes)});
    }
    for (const size_t k : {size_t{36}, size_t{112}, size_t{120}, size_t{124}, size_t{130}}) if (!known[k]) return false; f.settings = std::move(o); return true; // without these it would be no rock
}
bool numbers_of(const uint8_t* m, float (&o)[kNumbers]) { const uint8_t *b = nullptr, *q[2]{}; return careful(&b, m + 8, 8) && b && careful(q, b, 16) && q[0] && q[1] && careful(o, q[0], 4 * kNumbersA) && careful(o + kNumbersA, q[1], 4 * (kNumbers - kNumbersA)); }

// ---- putting it on ----
struct Worn { float own[kNumbers]; uint64_t ways[kWays], now_[kWays]; float covers[4]; uint8_t mark; }; std::unordered_map<const uint8_t*, Worn> g_worn; // paints that wear something else, by their place in memory: what they were when their piece was loaded, and the pictures they have now. mark: which rock their part was in its file (file_mark), 0: ground
bool put_on(uint8_t* m, uint8_t* places, const uint64_t* want, const float* have, const float* number, const Setting* s, size_t n, uint32_t count)
{
    __try {
        for (uint32_t i = 0; i < count; ++i) { const uint64_t was = get<uint64_t>(places, 8ull * i); if (was == want[i] || !(was & kIsPicture) || !(want[i] & kIsPicture)) continue; g_paints.use(reinterpret_cast<void*>(want[i] & ~kIsPicture), kOneUse); put<uint64_t>(places, 8ull * i, want[i]); g_paints.leave(reinterpret_cast<void*>(was & ~kIsPicture), kOneUse); g_paints.show(m, i); }
        for (; n; ++s, --n) { const size_t first = (s->block ? kNumbersA : 0) + s->at_ / 4; if (std::memcmp(have + first, number + first, s->bytes) != 0) g_paints.set(m, s->which, number + first, s->bytes); } return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
bool still_worn(const uint8_t* m, const Worn& w) { const uint8_t* q = nullptr; uint64_t is[kWays]{}; return careful(&q, m + 16, 8) && q && careful(is, q, 8ull * g_form_of_paint.places) && std::memcmp(is, w.now_, 8ull * g_form_of_paint.places) == 0; }
bool own_look(const uint8_t* m, uint8_t mark = 0) { const auto w = g_worn.find(m); if (w == g_worn.end()) return true; if (w->second.mark == mark && still_worn(m, w->second)) return false; g_worn.erase(w); return true; } // has a paint its own look? One whose piece was loaded afresh has, whatever we did to the one before. After a Save it can have the same pictures as we put on, now by its file: its mark tells
bool can_wear(const uint8_t* m) { return m && g_paints.good && !g_looks.empty() && learn_paint(m); }
struct Base { float number[kNumbers]; uint64_t ways[kWays]; bool counts; double often; int layout[4]; }; // the ground's own paint in a piece: every look is made out of it. counts: does the light of a point count, and how many times; which layout each of the four grounds reads
bool base_of(const uint8_t* m, Base& o)
{
    if (!can_wear(m)) return false; if (!own_look(m)) { const Worn& w = g_worn[m]; std::memcpy(o.number, w.own, sizeof o.number); std::memcpy(o.ways, w.ways, sizeof o.ways); } else { const uint8_t* q = nullptr; std::memset(o.ways, 0, sizeof o.ways); if (!numbers_of(m, o.number) || !careful(&q, m + 16, 8) || !q || !careful(o.ways, q, 8ull * g_form_of_paint.places)) return false; }
    o.counts = o.number[124] > .5f; o.often = o.counts ? o.number[116] : 1; for (int e = 0; e < 4; ++e) { o.layout[e] = static_cast<int>(o.number[36 + e]); if (o.layout[e] != 1 && o.layout[e] != 2) return false; } return o.often > .1;
}
bool wear(uint8_t* m, float* covers, int look, const Base* base, uint8_t mark = 0) // false: it stays as it is. base: the ground beside the rock; not needed for its own look. mark: file_mark()
{
    const bool own = own_look(m, mark); if (own && look == kOwnLook) return true; if (!can_wear(m)) return false; uint8_t* places = nullptr; float have[kNumbers], number[kNumbers]; uint64_t want[kWays]{}; const uint32_t n = g_form_of_paint.places; if (!careful(&places, m + 16, 8) || !places || !numbers_of(m, have)) return false;
    const RockLook* const l = look == kOwnLook || !base ? nullptr : look_at(look, base->counts); if (look != kOwnLook && !l) return false;
    if (l) { std::memcpy(want, base->ways, sizeof want); std::memcpy(number, base->number, sizeof number); for (uint32_t i = 0; i < n; ++i) if (l->picture[i]) { uint8_t* const e = g_paints.of(l->picture[i]); if (!e) return false; want[i] = reinterpret_cast<uint64_t>(e) | kIsPicture; } for (size_t i = 0; i < kNumbers; ++i) if (!std::isnan(l->number[i])) number[i] = l->number[i]; }
    if (own) { if (g_worn.size() > 3000) std::erase_if(g_worn, [](const auto& w) { return !still_worn(w.first, w.second); }); Worn w{}; std::memcpy(w.own, have, sizeof have); if (!careful(w.ways, places, 8ull * n)) return false; if (covers) std::memcpy(w.covers, covers, 16); w.mark = mark; g_worn[m] = w; }
    Worn& w = g_worn[m]; if (!l) { std::memcpy(want, w.ways, sizeof want); std::memcpy(number, w.own, sizeof number); }
    if (!put_on(m, places, want, have, number, g_form_of_paint.settings.data(), g_form_of_paint.settings.size(), n)) { g_paints.good = false; log("[Sculptor] A FAULT while the paint of a piece was changed: new rock shows only its color from now on"); return false; }
    for (uint32_t i = 0; i < n; ++i) w.now_[i] = get<uint64_t>(places, 8ull * i); if (covers) { std::memcpy(covers, w.covers, 16); if (l && look >= 0) covers[1] = std::min(covers[1], g_wall_size); } if (!l) g_worn.erase(m); return true;
}
