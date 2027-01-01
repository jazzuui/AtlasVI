// lamps.inl: the lights in the tunnels. They belong to the road and are worked out from it: nobody places them, they are in no list of things, and they come, go and bend with the tunnel.
// They are the game's own lamps, real objects like everything out of the Library, and only those near the eye stand there (things_view.inl).
struct Lamp { uint64_t model; float at[3], turn, lean[2]; Shine shine; }; std::vector<Lamp> g_lamps; // turn in degrees, lean: pitch and roll in radians
// along: which side of the model lies along the road (0 its x, 1 its y). gap: from one to the next, so that their pools of light touch on the road: parts of the tunnel's height, for those on the wall metres. pool: half the width of what one lights on the road, again a part of the height. wall: so high on both walls instead, over the roof of every truck; the model's x points into the wall. deep: so far its fixing reaches into the roof or the wall. wide: across the road, so that no gap shows over a lamp that hangs level under a round roof
// Tried in the game by day and by night (lmp1 to lmp13): most of its lamps light a room of 3 m and leave a road 7 m below them black, its own tunnel lamp makes round spots with black walls between them, a petrol station's lamp is off by day. These two give light at any hour, and Light makes it fill the tunnel
struct LampKind { const char* name; uint64_t model; int along; float gap, pool, wall, deep, wide; };
constexpr LampKind kLampKind[] = {{"None", 0, 0, 0, 0, 0, 0, 0}, {"Warm", 0x3E18F4EF2FDD3F70, 0, 1, .55f, 0, .02f, .74f}, {"White", 0x3E18F4EF2FDD3F70, 0, 1, .55f, 0, .02f, .74f}, {"Walls", 0x2CB01E087E0A8A73, 1, 12, 0, 5, .02f, 0}};
// Their light. reach: parts of the way from the lamp to the road it lights. night, day: how strong it is so many metres (from) over the road; farther away it needs more. The game's camera adapts like an eye: by night a strong light makes the land round the mouth black, by day a weak one makes a black hole of the tunnel, so it follows the hour, as in real tunnels. rgb: its colour by night, noon: by day; the game takes the colour out of a picture that is all orange, and a red car turns pink, so by day it is paler
struct Light { float reach, night, day, from; uint32_t rgb, noon; float sides; }; Light g_light[] = {{0, 0, 0, 1, 0, 0, 0}, {1.7f, 1.2f, 2800, 8, 0xFFAA54, 0xFFC88A, 0}, {1.7f, 1.2f, 2800, 8, 0xFFF4E6, 0xFFF4E6, 0}, {1.6f, 100, 50000, 12, 0xFFE8CD, 0xFFE8CD, .35f}};
constexpr float kLampsSeen = 420; // so far away they stand
int lamp_rows(const Look& l, float pool, float* at) // how many rows hang under the roof, and where beside the road's middle: over the lanes, not over the tunnel. One where all lanes lie in one pool of light, else one over the middle of each direction, two where a direction is wider than a pool
{
    const float r = pool * l.tall * 1.05f, half = (static_cast<float>(l.there + l.back) * l.lane + (l.back ? l.mid : 0)) / 2; if (half <= r) { at[0] = 0; return 1; }
    int n = 0; float from = -half; for (const int lanes : {l.there, l.back}) { if (!lanes) continue; const float wide = static_cast<float>(lanes) * l.lane; const int rows = wide / 2 > r ? 2 : 1; for (int i = 0; i < rows; ++i) at[n++] = from + (static_cast<float>(i) + .5f) * wide / static_cast<float>(rows); from += wide + l.mid; } return n; // the way there lies on the right
}
void lean_of(const float* x, const float* y, const float* z, float* lean, float* turn) // three axes at right angles, as the game's turns: first the roll, then the pitch, then the heading
{
    lean[0] = std::asin(std::clamp(y[2], -1.f, 1.f)); lean[1] = std::atan2(-x[2], z[2]); *turn = std::atan2(-y[0], y[1]) * 180 / kPi;
}
Shine shine_of(const LampKind& k, float way_) { const Light& g = g_light[&k - kLampKind]; const float more = way_ * way_ / (g.from * g.from); /* twice as far away: a quarter of the light */ return {g.reach * way_, g.night * more, g.day * more, g.rgb, g.noon, g.sides}; }
void hang(const LampKind& k, const Row_& m, const float* f, float half, float tall, bool round, float u, std::vector<Lamp>& out) // one lamp at this place of the road, u beside its middle. f: which way the road goes there, climbing
{
    const auto unit = [](float* v) { const float l = std::max(1e-6f, std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2])); for (int i = 0; i < 3; ++i) v[i] /= l; }; const auto times = [](const float* a, const float* b, float* o) { o[0] = a[1] * b[2] - a[2] * b[1]; o[1] = a[2] * b[0] - a[0] * b[2]; o[2] = a[0] * b[1] - a[1] * b[0]; };
    Arm a; a.round = round; a.tall = tall; const float n0 = std::max(.01f, std::hypot(m.side[0], m.side[1])), side[3] = {m.side[0] / n0, m.side[1] / n0, 0}; Lamp l{}; l.model = k.model; l.shine = shine_of(k, k.wall > 0 ? std::hypot(half, k.wall) : arch(a, std::fabs(u), half)); float x[3], y[3], z[3]; const float away = std::fabs(u);
    if (k.wall > 0) { // it stands upright on the wall
        const float g = u < 0 ? -1.f : 1.f; float w = half; if (round) { float lo = 0, hi = half; for (int i = 0; i < 20; ++i) { const float c = (lo + hi) / 2; (arch(a, c, half) > k.wall ? lo : hi) = c; } w = lo; } for (int i = 0; i < 3; ++i) l.at[i] = m.at[i] + side[i] * g * (w + k.deep); l.at[2] += k.wall;
        for (int i = 0; i < 3; ++i) x[i] = side[i] * g; z[0] = z[1] = 0; z[2] = 1; times(z, x, y); lean_of(x, y, z, l.lean, &l.turn); out.push_back(l); return; }
    const float high = arch(a, away, half), more = arch(a, std::min(away + .3f, half - .01f), half), less = arch(a, std::max(0.f, away - .3f), half), down = round && away > .05f ? (more - less) / .6f : 0; // how steeply the roof comes down there
    for (int i = 0; i < 3; ++i) y[i] = side[i]; y[2] = u < 0 ? -down : down; unit(y); /* it lies along a round roof */ float f_[3] = {f[0], f[1], f[2]}; unit(f_); times(f_, y, z); unit(z); times(y, z, x); unit(x); // x: along the road, y: to the left, z: up, out of the roof
    for (int i = 0; i < 3; ++i) l.at[i] = m.at[i] + side[i] * u + z[i] * k.deep; l.at[2] += high; if (k.along) { float t[3]; std::memcpy(t, x, 12); std::memcpy(x, y, 12); for (int i = 0; i < 3; ++i) x[i] = -x[i]; std::memcpy(y, t, 12); } lean_of(x, y, z, l.lean, &l.turn); out.push_back(l);
}
void lamps_of(const Way& w, std::vector<Lamp>& out)
{
    const LampKind& k = kLampKind[std::clamp(w.look.lamps, 0, static_cast<int>(std::size(kLampKind)) - 1)]; if (!k.model || !has_tunnel(w)) return; const std::vector<Row_> r = rows_of(w, 0, 0); if (r.size() < 2) return; const float len = std::max(.1f, r.back().s);
    float from = 0; for (const Stretch& q : w.parts) {
        const float a = from * len, b = std::min(1.f, q.until) * len; from = q.until; if (q.kind != 2 || b - a < 3) continue; const int n = std::max(1, static_cast<int>(std::lround((b - a) / (k.wall > 0 ? k.gap : k.gap * w.look.tall)))); size_t i = 1;
        for (int c = 0; c < n; ++c) { // evenly from mouth to mouth, half a gap at each end: where a tunnel goes on as another road the row goes on as well
            const float s = a + (static_cast<float>(c) + .5f) * (b - a) / static_cast<float>(n); while (i + 1 < r.size() && r[i].s < s) ++i; const Row_ &p = r[i - 1], &e = r[i]; const float d = std::max(.01f, e.s - p.s); const Row_ m = between(p, e, std::clamp((s - p.s) / d, 0.f, 1.f)); const float f[3] = {e.at[0] - p.at[0], e.at[1] - p.at[1], e.at[2] - p.at[2]}, half = m.wide + w.look.side();
            bool room_ = false; for (const bool end : {false, true}) if (const auto h = g_halls.find(end ? w.to : w.from); h != g_halls.end()) for (const Arm& o : h->second.arms) room_ |= o.way == w.id && o.end == end && (end ? len - s : s) < o.reach + 1; if (room_) continue; // where tunnels meet there is a room with a lamp of its own
            if (k.wall > 0) { hang(k, m, f, half, w.look.tall, w.look.round, half, out); hang(k, m, f, half, w.look.tall, w.look.round, -half, out); } else { float at_[4]; const int rows = lamp_rows(w.look, k.pool, at_); for (int q_ = 0; q_ < rows; ++q_) hang(k, m, f, half, w.look.tall, w.look.round, std::clamp(at_[q_], .8f - half, half - .8f), out); } } }
}
void lamps_in(const Hall& h, std::vector<Lamp>& out) // a room where tunnels meet: a ring of lamps under its flat roof, one in the middle of a small one
{
    const Way* w = nullptr; for (const Arm& a : h.arms) if (const Way* const q = way(a.way); q && kLampKind[std::clamp(q->look.lamps, 0, static_cast<int>(std::size(kLampKind)) - 1)].model) { w = q; break; } if (!w) return; int which = w->look.lamps; if (kLampKind[which].wall > 0) which = 2; const LampKind& k = kLampKind[which];
    const int n = h.r > 7 ? std::clamp(static_cast<int>(h.r * .55f), 4, 10) : 1; const float r = n > 1 ? h.r * .5f : 0; const Arm& a = h.arms.front(); const float at_ = std::atan2(a.r[1].at[1] - a.r[0].at[1], a.r[1].at[0] - a.r[0].at[0]);
    for (int i = 0; i < n; ++i) { const float t = at_ + 2 * kPi * (static_cast<float>(i) + .5f) / static_cast<float>(n); Lamp l{}; l.model = k.model; l.shine = shine_of(k, h.tall); l.at[0] = h.at[0] + std::cos(t) * r; l.at[1] = h.at[1] + std::sin(t) * r; l.at[2] = h.at[2] + h.tall + k.deep; l.turn = std::remainder((n > 1 ? t + (k.along ? 0 : kPi / 2) : at_ - (k.along ? kPi / 2 : 0)) * 180 / kPi, 360.f); out.push_back(l); }
}
void lamps_tick() // the roads have changed: where do the lamps hang now?
{
    static double last = 0; static uint64_t was = 0; if (now() - last < 150) return; last = now(); uint64_t h = 0xCBF29CE484222325; const auto in = [&](const void* p, size_t n) { for (size_t i = 0; i < n; ++i) h = (h ^ static_cast<const uint8_t*>(p)[i]) * 0x100000001B3; };
    for (const Way& w : g_roads.ways) if (has_tunnel(w)) { in(&w.id, 4); in(&w.from, 4); in(&w.to, 4); for (const Bend& b : w.p) { in(b.at, 12); in(b.in, 12); in(b.out, 12); } for (const Stretch& q : w.parts) { in(&q.until, 4); in(&q.kind, 4); } const float wide[3] = {w.look.width(), w.look.side(), w.look.tall}; in(wide, 12); const int how[3] = {w.look.lamps, w.look.round, w.look.sits}; in(how, 12); }
    for (const auto& [id, q] : g_halls) { (void)id; in(q.at, 12); in(&q.r, 4); in(&q.tall, 4); for (const Arm& a : q.arms) in(&a.way, 4), in(&a.reach, 4); }
    in(g_light, sizeof g_light); if (h == was) return; was = h; std::vector<Lamp> l; for (const Way& w : g_roads.ways) lamps_of(w, l); for (const auto& [id, q] : g_halls) { (void)id; lamps_in(q, l); } if (l.empty() && g_lamps.empty()) return; g_lamps = std::move(l); g_things_new = true; log("[Sculptor] tunnel lights: %zu lamps", g_lamps.size());
}
bool lamps_there() { return !g_lamps.empty(); }
float daylight(float hour) { return std::clamp(std::min(hour - 5.5f, 20.5f - hour) / 1.5f, 0.f, 1.f); } // 0 by night, 1 by day
float at_hour(float night, float day, float d) { return night > 0 && day > 0 ? night * std::pow(day / night, d) : night + (day - night) * d; } // at dawn in between as an eye sees it
uint32_t tint_at(const Shine& s, float d) { uint32_t o = 0xFF000000; for (int i = 0; i < 3; ++i) { const int n = 16 - 8 * i; const float a = static_cast<float>(s.rgb >> n & 255), b = static_cast<float>(s.noon >> n & 255); o |= static_cast<uint32_t>(a + (b - a) * d + .5f) << 8 * i; } return o; } // as the game keeps a colour: red in its lowest byte
// The game's calls for the lights of an object change all of them alike. A lamp has three or four: small ones that only light the lamp, and a big one that shines on the road; and that one throws shadows and draws beams in the air. All of them strong, with both, took the graphics card 6 ms a picture in a long tunnel, only the big one without both about 1 (lmp12, lmp13). So the editor goes to the lamp's own copy of that one itself, by the game's functions and behind the game's own lock, like its calls do
constexpr uint32_t kObjectOf = 0x00C51680, kLightsOf = 0x05162130, kLightOwn = 0x007C11B0, kLockIn = 0x00004B40, kLockOut = 0x04D9DAB0, kGameLock = 0x0AAD44E0, kShade = 0x180, kBeam = 0x1000;
bool lamps_can() // are these functions still what they were? If not, the lamps keep the light they have
{
    static int can = -1; if (can >= 0) return can == 1; constexpr Start kBegin[] = {{kObjectOf, {0x56, 0x48, 0x83, 0xEC, 0x20, 0xE8, 0x46, 0x5C}, {0x89, 0xC6, 0x48, 0x8B, 0x00, 0xBA, 0xDB, 0xCD}}, {kLightsOf, {0xB8, 0x11, 0x05, 0x00, 0x00, 0x48, 0x8D, 0x15}, {0xC1, 0x4C, 0x69, 0xC0, 0x38, 0x02, 0x00, 0x00}}, {kLightOwn, {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x82, 0xE0}, {0xA0, 0x00, 0x00, 0x00, 0x48, 0xC7, 0x44, 0x24}}, {kLockIn, {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x55, 0x53}, {0x8B, 0x19, 0x65, 0x48, 0x8B, 0x04, 0x25, 0x58}}, {kLockOut, {0x48, 0x8B, 0x01, 0xFF, 0x49, 0x10, 0x75, 0x2A}, {0xFF, 0xFF, 0x44, 0x8D, 0x48, 0xFF, 0x48, 0x89}}};
    if (!g_base) return false; can = 1; for (const Start& b : kBegin) { uint8_t is[24]; if (!careful(is, reinterpret_cast<const void*>(g_base + b.at_), sizeof is) || (std::memcmp(is, b.first, 8) != 0 && std::memcmp(is + 16, b.later, 8) != 0)) can = 0; } if (!can) log("[Sculptor] tunnel lights: the game's functions are not where they were: the lamps keep their own light"); return can == 1;
}
bool light_up(const uint64_t* h, int& big, float reach, float force, uint32_t colour, float sides) noexcept // false: it has no light yet, for its picture is not there
{
    bool done = false; void* const lock_ = reinterpret_cast<void*>(g_base + kGameLock);
    __try { reinterpret_cast<void (*)(void*)>(g_base + kLockIn)(lock_); __try {
        alignas(16) uint64_t q[2] = {h[0], h[1]}; const uint8_t* const e = reinterpret_cast<uint8_t* (*)(const uint64_t*)>(g_base + kObjectOf)(q); uint8_t* const s = e ? reinterpret_cast<uint8_t* (*)(uint32_t)>(g_base + kLightsOf)(*reinterpret_cast<const uint32_t*>(e + 0x9C)) : nullptr;
        const int n = s ? static_cast<int>(std::min(*reinterpret_cast<const uint32_t*>(s + 0x2C), 8u)) : 0; uint8_t* const* const l = n ? *reinterpret_cast<uint8_t** const*>(s + 0x30) : nullptr; int which = big >= 0 && (big & 15) < n ? big & 15 : -1, rest = big >= 0 ? big >> 4 : 0, side_ = 0;
        for (int k = 0; l && k < n; ++k) if (const uint8_t* const r = l[k] ? *reinterpret_cast<const uint8_t* const*>(l[k] + 0xE0) : nullptr; r) { const uint32_t f = *reinterpret_cast<const uint32_t*>(r + 0x98); if (f & kShade) which = k, rest = -1; else if (f & kBeam) side_ |= 1 << k; } if (rest < 0) rest = side_; // until they have been here the big one throws shadows, and those to the sides have a beam
        for (int k = 0; l && which >= 0 && k < n; ++k) if (uint8_t* const r = l[k] && (k == which || (sides > 0 && (rest >> k & 1))) ? reinterpret_cast<uint8_t* (*)(uint8_t*, uint8_t*, uint8_t)>(g_base + kLightOwn)(s, l[k], 0) : nullptr) { *reinterpret_cast<float*>(r + 0x0C) = reach; *reinterpret_cast<float*>(r + 0x2C) = k == which ? force : force * sides; *reinterpret_cast<uint32_t*>(r + 0x3C) = colour; *reinterpret_cast<uint32_t*>(r + 0x98) &= ~(kShade | kBeam); if (k == which) big = which | rest << 4, done = true; }
    } __finally { reinterpret_cast<void (*)(void*)>(g_base + kLockOut)(lock_); } } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } return done;
}
bool (*g_light_up)(const uint64_t*, int&, float, float, uint32_t, float) = light_up; // the tests have their own
void shine_tick() // it holds until the game puts the lamp's picture away: so soon after a lamp came, again a little later, and then every two seconds. That way the light also follows the hour
{
    static double looked = -1e9; static float day = 1; if (!lamps_there() || (g_light_up == light_up && !lamps_can())) return; const double t = now(); if (t - looked > 1000) { looked = t; day = daylight(hour_now()); }
    int left = 40; for (Stood& l : g_stood) { const Shine& s = l.shine; if (l.state != 2 || s.night <= 0 || t < l.lit) continue; l.lit = t + (g_light_up(l.h, l.main, s.reach, at_hour(s.night, s.day, day), tint_at(s, day), s.sides) ? std::clamp((t - l.born) / 2, 250., 2000.) : 120); if (!--left) break; }
}
std::vector<Want> live_lamps(float x, float y) // those near the eye, the nearest first
{
    std::vector<Want> o; const size_t most = g_most / 4; for (const Lamp& l : g_lamps) { const float d = std::hypot(l.at[0] - x, l.at[1] - y); if (d > kLampsSeen || g_unknown.count(l.model)) continue; Want w; w.part = true; w.t.model = l.model; w.t.free = true; std::memcpy(w.t.at, l.at, 12); w.t.turn = l.turn; w.shine = l.shine; w.lean[0] = l.lean[0]; w.lean[1] = l.lean[1]; w.low = .5f; w.seen = static_cast<uint32_t>(kLampsSeen) + 60; w.first = d; o.push_back(w); }
    std::sort(o.begin(), o.end(), [](const Want& a, const Want& b) { return a.first < b.first; }); if (o.size() > most) o.resize(most); return o;
}
