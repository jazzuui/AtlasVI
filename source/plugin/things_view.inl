// things_view.inl: the library's page, its tools, and the real objects in the game: the nearest ones are there, the others wait on the list
constexpr uint64_t kMake = 0x5649534543524F31, kFindIt = 0xB6C9BC961EBC05DD, kGone = 0x78DD3D9C6CE6EBD9, kGoneSoon = 0x18DF83E9A16B15F6, kMine = 0xF7D1A79123E63D77, kModelOk = 0xF848F103C6D37271, kThere = 0xD1F0E9882BD42914, kSeenFrom = 0x58378840A04BF80F, kTurnAll = 0x0121BBE16337CEB2;
constexpr size_t kMost = 230, kMostWithRoom = 1500; size_t g_most = kMost, g_most_wished = kMost; bool g_full = false; // the game has room for about 400 things made by scripts and stops when they are more; with more room (room.inl) for thousands
// what shall stand there: a placed thing, or a part of a house (part). lean: its pitch and roll in radians; low: how far its lowest point lies under its own middle; seen: from how far one sees it; rank: its place in the list of its house, walls and doors first, small things last
struct Want { Thing t; bool part = false; float lean[2]{}, low = 0; uint32_t seen = 900, rank = 0; }; bool same(const Want& a, const Want& b) { return a.part == b.part && same(a.t, b.t) && a.lean[0] == b.lean[0] && a.lean[1] == b.lean[1]; }
struct Stood : Want { uint64_t h[2]{}; int state = 0; double since = 0; bool gone = false; }; std::vector<Stood> g_stood; Stood g_ghost; std::unordered_set<uint64_t> g_unknown, g_absent; // absent: of the unknown ones, those the game says no to. It may say yes later, when their part of the map is there
// asked for and not there yet: a few at a time, never two of the same model, because the game gives no handle and each one has to be found
struct Ask { bool on = false, ghost = false, part = false; uint64_t model = 0; float at[3]{}, reach = 3; uint32_t seen = 900; double since = 0; }; std::array<Ask, 8> g_asks; std::vector<uint64_t> g_late; /* parts the game did not know when they were asked for */ bool g_things_new = true; size_t g_wanted = 0;
bool asked_for(uint64_t model) { for (const Ask& q : g_asks) if (q.on && q.model == model) return true; return false; } bool asking() { for (const Ask& q : g_asks) if (q.on) return true; return false; }
Call it(const Stood& l) { Call c; c.u(l.h[0]).u(l.h[1]); return c; }
void set_down(const Stood& l) // the editor counts a turn in degrees, the game in radians. 2: the order of the three turns (first the roll, then the pitch, then the heading)
{
    it(l).v(l.t.at[0], l.t.at[1], l.t.at[2]).u(0).u(0).u(0).f(0).go(kPlace); const float turn = std::remainder(l.t.turn, 360.f) * kPi / 180; if (l.part) it(l).v(l.lean[0], l.lean[1], turn).u(2).u(0).go(kTurnAll); else it(l).f(turn).go(kHeading);
}
void take_away(Stood& l)
{
    if (!(l.h[0] | l.h[1])) return; it(l).u(1).u(1).go(kMine); alignas(16) uint64_t h[4]{l.h[0], l.h[1]}; Call().u(reinterpret_cast<uint64_t>(h)).go(kGone);
    if (yes(kThere, it(l))) { it(l).go(kGoneSoon); it(l).v(l.t.at[0], l.t.at[1], -190).u(0).u(0).u(0).f(0).go(kPlace); static bool told = false; if (!told) { told = true; log("[Sculptor] an object stays after the first call: put away and asked again"); } } l.h[0] = l.h[1] = 0; l.state = 0;
}
const Item* chosen() { if (L.kind < 0 || L.kind >= static_cast<int>(g_kinds.size())) return nullptr; const Kind& k = g_kinds[static_cast<size_t>(L.kind)]; return &g_items[k.first + static_cast<uint32_t>(std::clamp(L.item, 0, static_cast<int>(k.count) - 1))]; }
void choose(int step_) // the next one; those this world does not know are left out
{
    if (g_kinds.empty()) return; const int n = static_cast<int>(g_kinds[static_cast<size_t>(L.kind)].count); L.way = step_ < 0 ? -1 : 1; if (step_) L.item = ((L.item + step_) % n + n) % n;
    for (int i = 0; i < n && g_unknown.count(chosen()->model); ++i) L.item = ((L.item + L.way) % n + n) % n;
}
void stand(Thing& t, float x, float y, float lift) { const Item* i = item_of(t.model); t.at[0] = x; t.at[1] = y; t.up = (i ? -bottom_of(*i) : 0) + lift; t.at[2] = land_for(t, x, y) + t.up; t.free = false; }
void touch_things() { if (!g_stroke_things) g_stroke_things = g_things; g_things_new = true; }
int thing_seen(float sx, float sy) // the thing whose box in the picture is under the mouse; of several the nearest, a small one before a big one behind it
{
    int best = -1; float rank = 9e9f; for (size_t i = 0; i < g_things.size(); ++i) {
        const Thing& t = g_things[i]; const Item* m = item_of(t.model); if (!m || std::hypot(t.at[0] - E.x, t.at[1] - E.y) > 1200) continue; const float a = t.turn * kPi / 180, co = std::cos(a), si = std::sin(a); float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; bool ok = true;
        for (int k = 0; k < 8 && ok; ++k) { const float u = k & 1 ? m->hi[0] : m->lo[0], v = k & 2 ? m->hi[1] : m->lo[1]; float x, y; ok = on_screen(t.at[0] + u * co - v * si, t.at[1] + u * si + v * co, t.at[2] + (k & 4 ? m->hi[2] : m->lo[2]), &x, &y); x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); }
        const float more = 5; if (!ok || sx < x0 - more || sx > x1 + more || sy < y0 - more || sy > y1 + more || hidden(t.at)) continue; const float d = std::hypot(t.at[0] - E.x, t.at[1] - E.y, t.at[2] - E.z) + std::hypot(x1 - x0, y1 - y0) * .05f; if (d < rank) { rank = d; best = static_cast<int>(i); } }
    return best;
}
void aim(Thing& t) // where the thing in the hand is: on the ground under the mouse, or so much nearer along the line of sight
{
    stand(t, E.at[0], E.at[1], L.lift); if (L.pull <= 0) return; const float d[3] = {E.at[0] - E.x, E.at[1] - E.y, E.at[2] - E.z}, l = std::max(1.f, std::hypot(d[0], d[1], d[2])), k = std::min(L.pull, std::max(0.f, l - 3)) / l, z = t.at[2] - d[2] * k; stand(t, E.at[0] - d[0] * k, E.at[1] - d[1] * k, 0); if (z > t.at[2]) { t.up += z - t.at[2]; t.at[2] = z; }
}
int thing_near(float x, float y) { int best = -1; float d = 1e9f; for (size_t i = 0; i < g_things.size(); ++i) { const Thing& t = g_things[i]; const Item* m = item_of(t.model); const float r = m ? std::max(m->hi[0] - m->lo[0], m->hi[1] - m->lo[1]) / 2 : 1, l = std::hypot(t.at[0] - x, t.at[1] - y); if (l < r + 2 && l < d) { d = l; best = static_cast<int>(i); } } return best; }
std::vector<Thing> row() // along the road under the mouse, beside it, looking at it
{
    std::vector<Thing> o; const Item* m = chosen(); if (!m || !E.hit) return o; const Near n = near_road(E.at[0], E.at[1], 9); const Way* w = n.way ? way(n.way) : nullptr; if (!w) return o; const std::vector<Dot> d = dots(w->p, 1); if (d.size() < 2) return o;
    const float deep = std::max(.2f, (m->hi[1] - m->lo[1]) / 2), more = .5f + std::min(deep, 3.f), len = d.back().s, start = std::min(L.gap / 2, len / 2); size_t k = 0; int turn_ = 0; const Taper t0 = taper_at(*w, false, len), t1 = taper_at(*w, true, len);
    for (float s = start; s < len && o.size() < 200; s += L.gap, ++turn_) { while (k + 1 < d.size() && d[k].s < s) ++k; const int part = kind_at(*w, s / len); if (part == 2) continue; float wide, mid_; width_at(w->look, t0, t1, s, len, &wide, &mid_);
        for (const float side : {1.f, -1.f}) { if ((L.side == 0 && side < 0) || (L.side == 1 && side > 0) || (L.side == 3 && (turn_ % 2 ? side > 0 : side < 0))) continue; Thing t; t.model = m->model; t.kind = L.kind; stand(t, d[k].at[0] + d[k].side[0] * (wide + more) * side, d[k].at[1] + d[k].side[1] * (wide + more) * side, L.lift); if (part == 1) { const float in_ = (wide - .4f) * side; t.at[0] = d[k].at[0] + d[k].side[0] * in_; t.at[1] = d[k].at[1] + d[k].side[1] * in_; t.at[2] = d[k].at[2] - m->lo[2] + L.lift; t.free = true; }
            t.turn = std::remainder(std::atan2(d[k].side[0] * side, -d[k].side[1] * side) * 180 / kPi + L.turn, 360.f); o.push_back(t); } }
    return o;
}
void things_click()
{
    if (L.tool == Put) { const Item* m = chosen(); if (!m) return; if (g_unknown.count(m->model)) return; Thing t; t.model = m->model; t.kind = L.kind; t.turn = L.turn; aim(t); touch_things(); g_things.push_back(t); }
    else if (L.tool == Row) { const std::vector<Thing> r = row(); if (r.empty()) { say("Click on one of your own roads", kDim); return; } touch_things(); g_things.insert(g_things.end(), r.begin(), r.end()); say(std::to_string(r.size()) + " placed along the road"); }
    else if (L.over < 0) say("Nothing of yours here", kDim); else if (L.tool == Shift) { touch_things(); L.held = L.over; } else { touch_things(); g_things.erase(g_things.begin() + L.over); L.over = -1; }
}
void things_drag() // the picked ones move together, each on its own height over the land
{
    const float dx = E.at[0] - Z.from[0], dy = E.at[1] - Z.from[1]; if (!E.hit || L.held < 0 || Z.was.size() != g_things.size()) return; if (!Z.moved && std::hypot(E.mx - Z.x, E.my - Z.y) < 4) return; if (!Z.moved) { Z.moved = true; touch_things(); }
    for (const int i : Z.things) { const Thing& w = Z.was[static_cast<size_t>(i)]; Thing& t = g_things[static_cast<size_t>(i)]; if (w.free) stand(t, w.at[0] + dx, w.at[1] + dy, 0); else { t.at[0] = w.at[0] + dx; t.at[1] = w.at[1] + dy; t.at[2] = land_for(t, t.at[0], t.at[1]) + w.up; } } g_things_new = true;
}
void things_let_go() { L.held = -1; Z.was.clear(); if (Z.moved || g_stroke_things) end_stroke(); Z.moved = false; } // each thing that was placed, and each row, is a step of its own
template <class F> void each_picked(F f) { std::erase_if(Z.things, [](int i) { return i < 0 || i >= static_cast<int>(g_things.size()); }); if (Z.things.empty()) return; lift_done(); if (Z.burst <= 0) end_stroke(); touch_things(); Z.burst = now(); for (const int i : Z.things) f(g_things[static_cast<size_t>(i)]); }
bool in_hand() { return L.on && !E.settings && ((L.tool == Put && chosen()) || (L.tool == Shift && !Z.things.empty())); } // is there something to turn, to push, to raise?
void turn_things(float by) { if (L.tool == Shift) each_picked([&](Thing& t) { t.turn = std::remainder(t.turn + by, 360.f); }); else L.turn = std::remainder(L.turn + by, 360.f); }
void things_down() { if (L.tool == Shift && !Z.things.empty()) { each_picked([](Thing& t) { stand(t, t.at[0], t.at[1], 0); }); say("On the ground", kAccent); } else if (L.tool == Put) { L.lift = 0; say("On the ground", kAccent); } else say("Pick something first", kDim); }
float turn_now() { return L.tool == Shift && !Z.things.empty() && Z.things.front() < static_cast<int>(g_things.size()) ? g_things[static_cast<size_t>(Z.things.front())].turn : L.turn; }
void turn_to(float a) { if (L.tool == Shift) turn_things(a - turn_now()); else L.turn = std::remainder(a, 360.f); }
void raise_things(float by) { if (L.tool == Shift && !Z.things.empty()) each_picked([&](Thing& t) { t.at[2] += by; t.up += by; }); else L.lift = std::clamp(L.lift + by, -50.f, 200.f); }
void push_things(float steps) // the wheel: along the line the camera looks, away or closer. Never into the ground
{
    if (L.tool != Shift) { const float l = std::hypot(E.at[0] - E.x, E.at[1] - E.y, E.at[2] - E.z); L.pull = std::clamp(L.pull - steps * std::max(.25f, (l - L.pull) * .06f), 0.f, std::max(0.f, l - 3)); if (L.pull < .1f) L.pull = 0; return; }
    float f[3]; forward(f); each_picked([&](Thing& t) { const float l = std::hypot(t.at[0] - E.x, t.at[1] - E.y, t.at[2] - E.z), k = std::max(steps * std::max(.25f, l * .06f), -std::max(0.f, l - 3)), z = t.at[2] + f[2] * k; Thing on = t; stand(on, t.at[0] + f[0] * k, t.at[1] + f[1] * k, 0); if (z > on.at[2]) { on.up += z - on.at[2]; on.at[2] = z; } t = on; });
}
bool ask_for(const Want& w, bool ghost) // made 30 m under its place, where nothing else is, found there, then set down: the game gives no handle. No: not now, too many are on their way
{
    const Thing& t = w.t; if (g_unknown.count(t.model) || asked_for(t.model)) return true; if (!yes(kModelOk, Call().u(t.model))) { if (g_unknown.insert(t.model).second) { g_absent.insert(t.model); if (w.part) g_late.push_back(t.model); } return true; }
    if (g_full && !ghost) return false; /* one of the game's stores is nearly full (room.inl) */ Ask* q = nullptr; for (Ask& a : g_asks) if (!a.on) { q = &a; break; } if (!q) return false; Call c; c.u(t.model).v(t.at[0], t.at[1], t.at[2] - 30).u(0); if (!c.go(kMake) || !static_cast<uint32_t>(c.c.returns[0])) return false;
    *q = {}; q->on = true; q->ghost = ghost; q->part = w.part; q->model = t.model; std::memcpy(q->at, t.at, 12); q->at[2] -= 30; q->reach = 3 + std::min(60.f, w.low); /* the game sets a thing down by its lowest point, but finds it by its middle: a house on stilts is 7 m away from where it was asked for, and so is a piece of wall that lies far beside its own zero point */ q->seen = w.seen; q->since = now(); return true;
}
uint32_t seen_from(uint64_t model) { const Item* i = item_of(model); if (i && i->hi[2] - i->lo[2] > 40) return static_cast<uint32_t>(std::clamp((i->hi[2] - i->lo[2]) * 30, 1200.f, 6000.f)); /* a skyscraper is seen from far out at sea */ return i && std::max(i->hi[0] - i->lo[0], i->hi[1] - i->lo[1]) > 6 && i->hi[2] - i->lo[2] > 2.5f ? 1200 : 900; }
void look_over_kind() // which things of the kind on show does the game know here? The others say so in the list instead of doing nothing
{
    static uint32_t at = 0; static int kind = -1; if (!g_open || !L.on || L.kind < 0 || L.kind >= static_cast<int>(g_kinds.size())) return; if (kind != L.kind) { kind = L.kind; at = 0; } const Kind& k = g_kinds[static_cast<size_t>(kind)]; if (!k.count) return;
    for (uint32_t n = 0; n < std::min(24u, k.count); ++n) { at = (at + 1) % k.count; const uint64_t m = g_items[k.first + at].model; if (yes(kModelOk, Call().u(m))) { if (g_absent.erase(m)) { g_unknown.erase(m); g_things_new = true; } } else if (g_unknown.insert(m).second) g_absent.insert(m); }
}
Want want_of(const Thing& t) { Want w; w.t = t; const Item* i = item_of(t.model); w.low = i ? std::fabs(i->lo[2]) + std::hypot(i->lo[0] + i->hi[0], i->lo[1] + i->hi[1]) / 2 : 0; w.seen = seen_from(t.model); return w; }
float part_seen(const HousePart& p) { return p.marks & 2 ? p.size * .6f + 20 : p.marks & 1 ? std::clamp(p.size * 12, 20.f, 250.f) : std::clamp(p.size * 60, 50.f, p.size > 40 ? 3000.f : 1200.f); } // small ones only from close by; what stands in a room, only from close to the house; the insides of its walls, only from inside or beside it
bool house_here(uint64_t m) { static std::unordered_set<uint64_t> known; if (g_unknown.count(m)) return false; if (known.count(m)) return true; if (yes(kModelOk, Call().u(m))) { known.insert(m); return true; } g_unknown.insert(m); g_absent.insert(m); return false; } // is the house itself in this game? If not, its doors and lamps must not hang in the air
using ByKind = std::unordered_map<uint64_t, std::vector<size_t>>; bool stands(const ByKind& there, const Want& w) { const auto f = there.find(w.t.model); return f != there.end() && std::any_of(f->second.begin(), f->second.end(), [&](size_t i) { return i < g_stood.size() && same(g_stood[i], w); }); } // is it there already?
void parts_of(const Thing& h, float x, float y, const ByKind& there, std::vector<Want>& out) // what belongs to a house and can be seen from here, turned and moved with it
{
    const auto f = g_parts_of.find(h.model); if (f == g_parts_of.end() || !S.whole || !house_here(h.model)) return; const float a = h.turn * kPi / 180, co = std::cos(a), si = std::sin(a);
    for (uint32_t i = 0; i < f->second.second; ++i) {
        const HousePart& p = g_parts[f->second.first + i]; if (std::hypot(h.at[0] - x, h.at[1] - y) > part_seen(p) * 1.2f + 65) continue; if (g_unknown.count(p.model)) continue; Want w; w.part = true; w.rank = i; w.t.model = p.model; w.t.free = true; w.t.at[0] = h.at[0] + p.at[0] * co - p.at[1] * si; w.t.at[1] = h.at[1] + p.at[0] * si + p.at[1] * co; w.t.at[2] = h.at[2] + p.at[2]; w.t.turn = h.turn + p.turn[2] * 180 / kPi; w.lean[0] = p.turn[0]; w.lean[1] = p.turn[1];
        const float seen = part_seen(p), far_ = std::hypot(w.t.at[0] - x, w.t.at[1] - y); w.low = static_cast<float>(p.marks >> 8) * .01f; w.seen = static_cast<uint32_t>(seen * 1.3f) + 20; if (far_ > seen * 1.2f + 15 || (far_ > seen && !stands(there, w))) continue; out.push_back(w); // one that is there already stays a little longer, so that nothing comes and goes on the edge
    }
}
struct GaveUp { uint64_t m = 0; double at = 0; int times = 0; }; std::vector<GaveUp> g_gave_up; // things that did not come in time: when the game is busy, a small one may take long. They are asked for again after a while, a few times
constexpr double kPatience = 20000, kAskAgain = 30000; constexpr int kGiveUps = 6;
void give_up(uint64_t m)
{
    g_unknown.insert(m); for (GaveUp& g : g_gave_up) if (g.m == m) { g.at = now(); ++g.times; return; } g_gave_up.push_back({m, now(), 1}); log("[Sculptor] the object 0x%016llX does not come, asked again later", static_cast<unsigned long long>(m));
}
void late_ones() // a part the game did not know when it was asked for: its list may have come in the meantime
{
    static double last = 0; if ((g_late.empty() && g_gave_up.empty()) || now() - last < 3000) return; last = now();
    for (GaveUp& g : g_gave_up) if (g.at > 0 && g.times < kGiveUps && now() - g.at > kAskAgain) { g.at = 0; if (!g_absent.count(g.m)) { g_unknown.erase(g.m); g_things_new = true; } }
    const size_t n = g_late.size(); std::erase_if(g_late, [](uint64_t m) { if (!yes(kModelOk, Call().u(m))) return false; g_unknown.erase(m); g_absent.erase(m); return true; }); if (g_late.size() != n) { g_things_new = true; log("[Sculptor] %zu parts of houses are known now, %zu are not", n - g_late.size(), g_late.size()); }
}
void tend_things()
{
    fit_tick(); look_over_kind(); late_ones();
    const bool ghost = g_open && L.on && !E.settings && L.tool == Put && E.hit && chosen(); if (g_things.empty() && g_stood.empty() && !ghost && !asking() && !g_ghost.state) return;
    const double t0 = now(); static float mx = 0, my = 0; static double asked = -1e9; if (!g_open && t0 - asked > 1000 && know_me()) { asked = t0; float a[3]; where_am_i(a); mx = a[0]; my = a[1]; } const float cx = g_open ? E.x : mx, cy = g_open ? E.y : my;
    if (!E.pressing) for (Thing& t : g_things) if (!t.free) { const float z = land_for(t, t.at[0], t.at[1]) + t.up; if (std::fabs(z - t.at[2]) > .03f) { t.at[2] = z; g_things_new = true; } } // the land went up or down under it
    for (Ask& q : g_asks) if (q.on) { // is it there by now?
        uint64_t h[2]{}; for (const uint64_t mine : {1ull, 0ull}) { Call c; c.v(q.at[0], q.at[1], q.at[2]).f(q.reach).u(q.model).u(0).u(mine); if (c.go(kFindIt) && (c.c.returns[0] | c.c.returns[1])) { h[0] = c.c.returns[0]; h[1] = c.c.returns[1]; break; } }
        const auto is_it = [&](const Stood& l) { return l.state && l.h[0] == h[0] && l.h[1] == h[1]; }; if ((h[0] | h[1]) && (is_it(g_ghost) || std::any_of(g_stood.begin(), g_stood.end(), is_it))) h[0] = h[1] = 0; // one that stands there already
        if (h[0] | h[1]) { q.on = false; Stood fresh; fresh.h[0] = h[0]; fresh.h[1] = h[1]; fresh.state = 2; it(fresh).u(1).go(kFreeze); it(fresh).u(q.seen).go(kSeenFrom); bool used = false; if (q.ghost && g_ghost.t.model == q.model && !g_ghost.state) { static_cast<Want&>(fresh) = g_ghost; g_ghost = fresh; it(g_ghost).u(0).u(0).u(0).go(kSolid); used = true; } else for (Stood& l : g_stood) if (!l.state && l.t.model == q.model && l.part == q.part) { l.h[0] = h[0]; l.h[1] = h[1]; l.state = 2; set_down(l); used = true; break; } if (!used) { fresh.t.model = q.model; std::memcpy(fresh.t.at, q.at, 12); take_away(fresh); } }
        else if (t0 - q.since > kPatience) { give_up(q.model); q.on = false; }
    }
    if (ghost) { const Item* m = chosen(); if (g_ghost.t.model != m->model) { if (g_ghost.state) take_away(g_ghost); g_ghost = {}; g_ghost.t.model = m->model; g_ghost.since = t0; } g_ghost.t.turn = L.turn; aim(g_ghost.t); if (g_ghost.state) set_down(g_ghost); else if (g_unknown.count(m->model)) { if (L.tried++ < 40) choose(0); } else if (t0 - g_ghost.since > 120) { L.tried = 0; ask_for(want_of(g_ghost.t), true); } }
    else if (g_ghost.state) { take_away(g_ghost); g_ghost = {}; }
    static double last = 0; static float lx = 1e9f, ly = 1e9f; if ((g_things_new && t0 - last > 60) || (t0 - last > 1000 && std::hypot(cx - lx, cy - ly) > (g_parts_of.empty() ? 40.f : 15.f))) {
        last = t0; lx = cx; ly = cy; g_things_new = false; std::vector<Want> near_, more; ByKind there; for (size_t i = 0; i < g_stood.size(); ++i) there[g_stood[i].t.model].push_back(i); for (const Thing& t : g_things) { const float far_ = std::hypot(t.at[0] - cx, t.at[1] - cy); const float reach_ = static_cast<float>(seen_from(t.model)); if (far_ < std::max(1200.f, reach_) && !g_unknown.count(t.model)) near_.push_back(want_of(t)); if (far_ < std::max(1300.f, std::min(reach_, 3000.f))) parts_of(t, cx, cy, there, more); }
        const auto far_of = [&](const Want& w) { return std::hypot(w.t.at[0] - cx, w.t.at[1] - cy) + static_cast<float>(w.rank) * .25f; }; const auto nearer = [&](const Want& a, const Want& b) { return far_of(a) < far_of(b); }; std::stable_sort(near_.begin(), near_.end(), nearer); std::stable_sort(more.begin(), more.end(), nearer);
        const size_t kept = std::min(more.size(), g_most / 3); if (near_.size() > g_most - kept) near_.resize(g_most - kept); if (more.size() > g_most - near_.size()) more.resize(g_most - near_.size()); near_.insert(near_.end(), more.begin(), more.end()); // the nearest ones. What the user placed comes first, but a third of the room is kept for the parts of houses: of a house its walls and doors before its small things
        std::vector<uint8_t> met(near_.size(), 0); ByKind by; for (size_t i = 0; i < near_.size(); ++i) by[near_[i].t.model].push_back(i); g_wanted = near_.size();
        for (Stood& l : g_stood) { l.gone = true; if (const auto f = by.find(l.t.model); f != by.end()) for (const size_t i : f->second) if (!met[i] && same(l, near_[i])) { met[i] = 1; l.gone = false; l.rank = near_[i].rank; break; } }
        for (Stood& l : g_stood) if (l.gone) if (const auto f = by.find(l.t.model); f != by.end()) for (const size_t i : f->second) if (!met[i] && l.part == near_[i].part) { met[i] = 1; l.gone = false; static_cast<Want&>(l) = near_[i]; if (l.state) set_down(l); break; } // the same kind of thing is wanted elsewhere: it just moves
        for (Stood& l : g_stood) if (l.gone) take_away(l);
        std::erase_if(g_stood, [](const Stood& l) { return l.gone; }); for (size_t i = 0; i < near_.size(); ++i) if (!met[i]) { Stood l; static_cast<Want&>(l) = near_[i]; g_stood.push_back(l); }
    }
    for (Stood& l : g_stood) if (!l.state && !g_unknown.count(l.t.model) && !asked_for(l.t.model) && !ask_for(l, false)) break;
}
void cage(const Thing& t, Colour c, float s) // the box around a thing
{
    const Item* m = item_of(t.model); if (!m) return; const float a = t.turn * kPi / 180, co = std::cos(a), si = std::sin(a); float x[8], y[8]; bool ok[8];
    for (int i = 0; i < 8; ++i) { const float u = i & 1 ? m->hi[0] : m->lo[0], v = i & 2 ? m->hi[1] : m->lo[1]; ok[i] = on_screen(t.at[0] + u * co - v * si, t.at[1] + u * si + v * co, t.at[2] + (i & 4 ? m->hi[2] : m->lo[2]), &x[i], &y[i]); }
    for (int i = 0; i < 8; ++i) for (const int b : {1, 2, 4}) if (!(i & b) && ok[i] && ok[i | b]) line(x[i], y[i], x[i | b], y[i | b], c, 2 * s);
}
void draw_things(float s)
{
    if (E.settings) return; for (const int i : Z.things_) if (i < static_cast<int>(g_things.size())) cage(g_things[static_cast<size_t>(i)], L.on && L.tool == Shift ? kMark : kWrong, s); if (!L.on) return; for (const int i : Z.things) if (i < static_cast<int>(g_things.size())) cage(g_things[static_cast<size_t>(i)], kMark, s);
    if (g_looking) return; if (!E.hit || E.over_) { L.over = -1; return; } L.over = L.held >= 0 ? L.held : placing() ? -1 : thing_seen(E.mx, E.my);
    if (L.over >= 0 && L.over < static_cast<int>(g_things.size())) cage(g_things[static_cast<size_t>(L.over)], L.tool == Away ? kWrong : kMark, s); if (L.tool == Put && chosen()) { Thing t = g_ghost.t; if (t.model == chosen()->model) cage(t, g_ghost.state ? kMark : kText, s); } if (L.tool == Row) for (const Thing& t : row()) cage(t, kMark, s);
}
std::string size_of(const Item& m) { return length(m.hi[0] - m.lo[0]) + " x " + length(m.hi[1] - m.lo[1]) + ", " + length(m.hi[2] - m.lo[2]) + " high"; }
std::string things_info() { if (g_kinds.empty()) return "The library is missing"; const Item* m = placing() ? chosen() : L.over >= 0 && L.over < static_cast<int>(g_things.size()) ? item_of(g_things[static_cast<size_t>(L.over)].model) : nullptr; if (L.tool == Shift && !Z.things.empty()) return std::to_string(Z.things.size()) + " picked. Drag to move, Q and E turn, wheel: away or closer, Page Up and Page Down"; if (L.tool == Put && L.pull > 0 && m) return size_of(*m) + "   In the air: " + length(g_ghost.t.up + m->lo[2]); return m ? size_of(*m) : L.tool == Away ? "Click a thing, or drag a square. Hold Alt and drag: wipe away anything" : L.tool == Shift ? "Click a thing, or drag a square around some" : "Point at one of your roads"; }
