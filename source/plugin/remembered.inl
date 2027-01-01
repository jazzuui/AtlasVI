// remembered.inl: finished pieces of ground, kept for when they come back. Turning the camera makes the game drop pieces and load them again, as they stand in their files. On land that is not saved yet each of them had to be bent
// and to get its rock again: 60 at once took 60 ms on eight cores, and one saw that as a jerk (2026-12-31). Now a piece that has been made once is copied.
// What is kept is good for exactly what it was made of: everything that goes into a piece (its bytes as they were loaded, land, paint and rock of the fields round it, the mouths of tunnels, the map's rules) is made into one number, and a kept piece
// with another number does not count. So nobody who changes something has to think of this file.
#include <intrin.h>
struct Mark // many bytes into one number, about 10 GB a second
{
    uint64_t a = 0x9E3779B97F4A7C15ull, b = 0xC2B2AE3D27D4EB4Full;
    void add(const void* p, size_t n)
    {
        const uint8_t* q = static_cast<const uint8_t*>(p); const auto mix = [](uint64_t x, uint64_t y) { uint64_t h; const uint64_t l = _umul128(x, y, &h); return l ^ h; }; uint64_t w[4]; b += n;
        for (; n >= 32; q += 32, n -= 32) { std::memcpy(w, q, 32); a = mix(w[0] ^ 0xA0761D6478BD642Full ^ a, w[1] ^ 0xE7037ED1A0B428DBull); b = mix(w[2] ^ 0x8EBC6AF09C88C6E3ull ^ b, w[3] ^ 0x589965CC75374CC3ull); }
        if (n) { std::memset(w, 0, 32); std::memcpy(w, q, n); a = mix(w[0] ^ 0xA0761D6478BD642Full ^ a, w[1] ^ 0xE7037ED1A0B428DBull); b = mix(w[2] ^ 0x8EBC6AF09C88C6E3ull ^ b, w[3] ^ 0x589965CC75374CC3ull); }
    }
    template <class T> void one(const T& v) { static_assert(std::is_trivially_copyable_v<T>); add(&v, sizeof v); }
    bool operator==(const Mark& o) const { return a == o.a && b == o.b; }
};
struct KeptPart { uint32_t has = 0; bool repaint = false, tinted = false, holed = false, laid = false; int ruled = -1; int kind = -1, keep[2]{}; std::array<uint8_t, 32> head{}; std::vector<uint8_t> lists, groups; }; // has: a bit for each of its lists that is kept here (place, facing, light, mixture, near, wide). Heights and faces are not, when they are those of the first part; the others are not, when they are still as they were loaded. head: where its heights begin, and their steps
struct KeptPiece { Mark made_of; float lo = 0, hi = 0, r = 0; std::vector<KeptPart> parts; std::vector<Asked> asked; size_t bytes = 0; uint64_t used = 0; };
struct { std::mutex lock; std::unordered_map<uint64_t, std::shared_ptr<KeptPiece>> of; size_t bytes = 0; uint64_t clock = 0; std::atomic<uint32_t> found{0}, made{0}; bool off = false; } g_remembered; // by the place of the tile (name_of()). off: tests only
size_t room_to_remember() // a fortieth of the PC's memory, 256 to 800 MB
{
    static const size_t most = [] { MEMORYSTATUSEX m{}; m.dwLength = sizeof m; const uint64_t all = GlobalMemoryStatusEx(&m) ? m.ullTotalPhys : 0; return static_cast<size_t>(std::clamp<uint64_t>(all / 40, 256ull << 20, 800ull << 20)); }(); return most;
}
constexpr float kRememberUpTo = 64; // half as wide as the widest piece that is kept: the near ones, which come and go
uint64_t name_of(const Tile& t) { Mark m; m.one(t.x); m.one(t.y); m.one(t.z); m.one(t.half); m.one(t.kind); m.one(t.number); m.one(t.inside); return m.a ^ m.b; }
bool can_remember(const Tile& t) { return !g_remembered.off && t.half <= kRememberUpTo && !goes_down(t); }
template <class M> void mark_fields(Mark& m, const M& all, int i0, int j0, int i1, int j1) { for (int j = j0; j <= j1; ++j) for (int i = i0; i <= i1; ++i) { const auto a = all.find(key(i, j)); m.one(static_cast<uint8_t>(a != all.end())); if (a != all.end()) m.add(a->second.data(), sizeof a->second); } }
Mark as_loaded(const Tile& t, const std::vector<Part>& parts) // the parts as they came out of their file
{
    Mark m; m.one(name_of(t)); m.one(parts.size());
    for (const Part& p : parts) { m.add(p.points, p.point_bytes); m.add(p.groups, p.group_bytes + corner_bytes(p) + 2ull * get<uint32_t>(p.groups, 8)); m.one(p.n); for (const int v : {p.place, p.facing, p.mixed, p.light, p.near_, p.wide, p.axes, p.kind, p.keep[0], p.keep[1], p.first, p.first_keep[0], p.first_keep[1], static_cast<int>(p.rock), static_cast<int>(p.paint != nullptr)}) m.one(v); }
    return m;
}
Mark made_of(Mark m, const Tile& t) // m: as_loaded()
{
    const float r = t.half + 12; const int i0 = down(static_cast<int>(std::floor(t.x - r))), i1 = down(static_cast<int>(std::ceil(t.x + r))), j0 = down(static_cast<int>(std::floor(t.y - r))), j1 = down(static_cast<int>(std::ceil(t.y + r)));
    mark_fields(m, g_change, i0, j0, i1, j1); mark_fields(m, g_fit, i0, j0, i1, j1); mark_fields(m, g_built, i0, j0, i1, j1); mark_fields(m, g_paint, i0, j0, i1, j1); mark_fields(m, g_built_paint, i0, j0, i1, j1); mark_fields(m, g_stone, i0, j0, i1, j1); // the paint of a point needs the fields that are built only where the plan has some
    m.one(g_paint.empty()); m.one(g_stone.empty()); m.one(g_rock.on); m.one(g_rock.steep); m.one(g_rock.kind); for (const Gate& g : g_gates) if (std::fabs(g.x - t.x) < t.half + g.half + 8 && std::fabs(g.y - t.y) < t.half + g.half + 8) m.one(g);
    for (const Hem& h : g_hems) if (hem_near(h, t.x, t.y, t.half)) m.one(h);
    const auto& L = g_ground_look; for (const bool b : {L.known, L.ready, L.counts, L.soft, L.moved, std::binary_search(L.bare.begin(), L.bare.end(), t.number)}) m.one(b); m.one(L.often); m.add(L.small, sizeof L.small); m.add(L.layout, sizeof L.layout); m.one(L.shade); return m;
}
struct List { int at; size_t bytes; };
std::array<List, 6> lists_of(const Part& p) { const size_t n = p.n; return {{{p.place, 8 * n}, {p.facing, 4 * n}, {p.light, 4 * n}, {p.mixed, 4 * n}, {p.near_, 8 * n}, {p.wide, 8 * n}}}; }
void drop_oldest(size_t room) // the lock is held
{
    if (g_remembered.bytes + room <= room_to_remember()) return; std::vector<std::pair<uint64_t, uint64_t>> l; for (const auto& [k, v] : g_remembered.of) l.push_back({v->used, k}); std::sort(l.begin(), l.end());
    for (const auto& [used, k] : l) { if (g_remembered.bytes + room <= room_to_remember() * 3 / 4) break; const auto i = g_remembered.of.find(k); g_remembered.bytes -= i->second->bytes; g_remembered.of.erase(i); }
}
void keep_piece(const Tile& t, const std::vector<Part>& parts, const Mark& of, std::vector<Asked> asked, float lo, float hi) // it has just been made
{
    auto k = std::make_shared<KeptPiece>(); k->made_of = of; k->lo = lo; k->hi = hi; k->asked = std::move(asked); size_t bytes = sizeof(KeptPiece) + k->asked.capacity() * sizeof(Asked); const Part& A = parts[0];
    for (size_t i = 0; i < parts.size(); ++i) {
        const Part& p = parts[i]; KeptPart q; q.repaint = p.repaint; q.tinted = p.tinted; q.holed = p.holed; q.ruled = p.ruled; q.laid = p.laid; q.kind = p.kind; q.keep[0] = p.keep[0]; q.keep[1] = p.keep[1]; std::memcpy(q.head.data(), p.points + 96, 32); const auto all = lists_of(p);
        const auto as_first = [&](int from, int its) { return i && p.n == A.n && from >= 0 && its >= 0; }; const auto same = [](const void* a, const void* b, size_t n) { return std::memcmp(a, b, n) == 0; };
        const bool shown = p.tinted || p.laid || (i && p.kind >= 0); // only then rock_over() has laid its pictures anew
        const bool leave[6] = {as_first(p.place, A.place) && same(p.points + p.place, A.points + A.place, all[0].bytes), as_first(p.facing, A.facing) && same(p.points + p.facing, A.points + A.facing, all[1].bytes), p.light >= 0 && p.was_light.size() == p.n && same(p.points + p.light, p.was_light.data(), all[2].bytes), p.mixed >= 0 && p.was_mix.size() == p.n && same(p.points + p.mixed, p.was_mix.data(), all[3].bytes), !shown, !shown};
        size_t much = 0; for (size_t e = 0; e < 6; ++e) if (all[e].at >= 0 && !leave[e]) q.has |= 1u << e, much += all[e].bytes; q.lists.resize(much); uint8_t* to = q.lists.data(); for (size_t e = 0; e < 6; ++e) if (q.has >> e & 1) { std::memcpy(to, p.points + all[e].at, all[e].bytes); to += all[e].bytes; }
        q.groups.assign(p.groups, p.groups + p.group_bytes + (p.holed ? corner_bytes(p) : 0)); bytes += q.lists.capacity() + q.groups.capacity() + sizeof(KeptPart); k->parts.push_back(std::move(q));
    }
    k->bytes = bytes; const uint64_t name = name_of(t); std::lock_guard g(g_remembered.lock); k->used = ++g_remembered.clock; if (const auto was = g_remembered.of.find(name); was != g_remembered.of.end()) { g_remembered.bytes -= was->second->bytes; g_remembered.of.erase(was); } drop_oldest(bytes); g_remembered.of[name] = k; g_remembered.bytes += bytes; ++g_remembered.made;
}
bool piece_kept(const Tile& t, std::vector<Part>& parts, const Mark& of, float* lo, float* hi) // the piece lies as it was loaded, and remember() was there. True: it is finished
{
    std::shared_ptr<KeptPiece> k; { std::lock_guard g(g_remembered.lock); const auto i = g_remembered.of.find(name_of(t)); if (i == g_remembered.of.end()) return false; if (!(i->second->made_of == of) || i->second->parts.size() != parts.size()) { g_remembered.bytes -= i->second->bytes; g_remembered.of.erase(i); return false; } k = i->second; k->used = ++g_remembered.clock; }
    // the same questions once more: the paints must answer as they did then (a picture may not have been there yet), and this piece must wear its own
    const auto again = [&] {
        Base base{}; for (const Asked& a : k->asked) {
            const Part& p = parts[static_cast<size_t>(a.part)]; bool yes = false; if (a.what == 0) { yes = base_of(p.paint, base); if (yes && a.yes && (base.counts != a.counts || base.often != a.often || std::memcmp(base.layout, a.layout, sizeof a.layout) != 0)) return false; } else if (a.what == 1) yes = can_wear(p.paint); else yes = wear(p.paint, p.covers, a.look, a.own ? nullptr : &base, a.mark);
            if (yes != a.yes) return false;
        } return true; }; if (!k->asked.empty() && !by_tick(again)) return false;
    for (size_t i = 0; i < parts.size(); ++i) {
        Part& p = parts[i]; const KeptPart& q = k->parts[i]; if (q.holed && p.was_corners.empty()) { const uint32_t* const w = corners_of(p); p.was_corners.assign(w, w + get<uint32_t>(p.groups, 4)); }
        if (q.tinted && p.was_near.empty() && p.near_ >= 0 && p.wide >= 0) { p.was_near.resize(2ull * p.n); p.was_wide.resize(2ull * p.n); std::memcpy(p.was_near.data(), p.points + p.near_, 8ull * p.n); std::memcpy(p.was_wide.data(), p.points + p.wide, 8ull * p.n); }
        const auto all = lists_of(p); const Part& A = parts[0]; const uint8_t* from = q.lists.data(); for (size_t e = 0; e < 6; ++e) if (q.has >> e & 1) { std::memcpy(p.points + all[e].at, from, all[e].bytes); from += all[e].bytes; } else if (i && e == 0) std::memcpy(p.points + p.place, A.points + A.place, all[e].bytes); else if (i && e == 1 && p.facing >= 0) std::memcpy(p.points + p.facing, A.points + A.facing, all[e].bytes);
        std::memcpy(p.points + 96, q.head.data(), 32); std::memcpy(p.groups, q.groups.data(), q.groups.size()); std::memcpy(p.wrote.data(), p.points, 128); p.repaint = q.repaint; p.tinted = q.tinted; p.holed = q.holed; p.ruled = q.ruled; p.laid = q.laid; p.kind = q.kind; p.keep[0] = q.keep[0]; p.keep[1] = q.keep[1];
    }
    *lo = k->lo; *hi = k->hi; ++g_remembered.found; return true;
}
// A piece that is changed while it stands there (under a brush) is not kept at each step, but as soon as it rests: when it comes back for the first time it is there already
struct Rest { Mark loaded, of; std::vector<Asked> asked; float lo = 0, hi = 0; double at = 0; bool waits = false; }; // loaded: as it came out of its file; of: what it was made of the last time
void keep_resting(uint8_t* d, const Tile& t, struct Live& l)
{
    Rest& r = *l.rest; r.waits = false; if (g_remembered.off) return; std::vector<Part> found; if (!read_parts(d, found) || found.size() != l.parts.size()) return; for (size_t i = 0; i < found.size(); ++i) if (found[i].points != l.parts[i].points || std::memcmp(found[i].points, l.parts[i].wrote.data(), 128) != 0) return; // another one lies there meanwhile
    keep_piece(t, l.parts, r.of, r.asked, r.lo, r.hi);
}
void forget_pieces() { std::lock_guard g(g_remembered.lock); g_remembered.of.clear(); g_remembered.bytes = 0; } // all of it is built now: nothing has to be bent any more
