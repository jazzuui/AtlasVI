// mountains.inl: the tool Mountain: a whole mountain with one click, added onto the land that is there. Four shapes (mountain.hpp), each as high, as long and as wide as one likes, and turned. What stands there afterwards is land like any other.
// A shape takes a quarter of a second to make: a helper does it, and the one that comes next ahead of time. Laying a mountain down is spread over the ticks, a few milliseconds each; it is seen when all of it is there, and is one step for Undo.
constexpr float kMountLow = 10, kMountSmall = 60, kMountMost = 5200, kMountThin = .25f, kMountSteep = .5f, kMountHigh = std::min(kLandTop, kMountMost * kMountSteep); // metres: the lowest; the shortest and the longest. The shorter side is at least so much of the longer one, the height at most so much of the shorter side: steeper than that the ground can't show it, and mountain.hpp ends there too
constexpr double kMountTick = 2; constexpr int kMountNet = 49; constexpr size_t kMountsKept = 6, kMountsWait = 8; // milliseconds of work in one tick; places each way in the net it is seen by; shapes kept ready; clicks that may wait
enum { IdMountHigh = 3500, IdMountLong, IdMountWide, IdMountTurn, IdMountNew, IdMountKind /* + which shape */, IdMountEnd = IdMountKind + static_cast<int>(mountain::Kinds) };
constexpr const char* kMountKind[mountain::Kinds] = {"Sharp peak", "Long ridge", "Broad mountain", "Volcano"}; constexpr const char* kMountKey[mountain::Kinds] = {"tool_mountain_peak", "tool_mountain_ridge", "tool_mountain_broad", "tool_mountain_volcano"};
struct MountSize { float high, along, across, turn; int seed; bool operator==(const MountSize&) const = default; }; // metres; turn: degrees, the way it is long, against the clock from east; seed: which of all the mountains of this shape
constexpr std::array<MountSize, mountain::Kinds> kMountUsual = {{{300, 1000, 1000, 0, 2}, {250, 1400, 1200, 0, 2}, {250, 1200, 1200, 0, 1}, {300, 1200, 1200, 0, 7}}}; // about as long for their width as these shapes are by themselves
struct { int kind = mountain::Peak; std::array<MountSize, mountain::Kinds> l = kMountUsual; } g_mount; // every shape keeps its own sizes
MountSize& mount_size() { return g_mount.l[static_cast<size_t>(g_mount.kind)]; }
bool mount_on() { return g_set.tool == Mountain && !E.settings && !W.on && !R.on && !L.on && !C.on && !Paint.on && !Pl.on; } // is it the tool in the hand?
struct MountFit { float high, along, across; bool thin, steep; };
MountFit mount_fit(const MountSize& q) // the sizes it really gets. What was wished for stays kept: made longer again, it has its height again
{
    MountFit o{q.high, q.along, q.across, false, false}; const float least = std::max(o.along, o.across) * kMountThin; float& shorter = o.along < o.across ? o.along : o.across; if (shorter < least - .5f) { shorter = least; o.thin = true; }
    if (const float most = shorter * kMountSteep; o.high > most + .5f) { o.high = most; o.steep = true; } return o;
}

// ---- the helper that makes the shapes ----
struct MountShape // one shape as it is by itself, counted in widths from its middle: how far its foot (a hundredth of its height) and all of it reach to the left, right, below and above. For five heights: a very high one is broader at the top (mountain.hpp), and that moves its foot a little. top: where its highest place is
{
    int kind = 0, seed = 0; std::array<std::array<float, 4>, 5> foot{}, all{}; std::array<float, 2> top{};
};
float mount_toe(const mountain::Placed& p, float z) // a very steep peak or volcano gets its bulk by a power under one (mountain.hpp), and that makes a wall, metres high, of the last few centimetres of its foot. So there it runs out once more; no slope gets steeper by it
{
    if (p.full >= 1 || z <= 0) return z; const float toe = (1 - p.full) * .06f, t = z / p.look.high; return z * t / (t + toe) * (1 + toe);
}
constexpr float mount_steep(size_t i) { return .25f + static_cast<float>(i) * .0567f; } // how high for its width the five are
std::shared_ptr<const MountShape> mount_measure(int kind, int seed)
{
    auto o = std::make_shared<MountShape>(); o->kind = kind; o->seed = seed; constexpr float wide_ = 1200, gap = 4;
    for (size_t i = 0; i < o->foot.size(); ++i) {
        if (i && kind != mountain::Peak && kind != mountain::Volcano) { o->foot[i] = o->foot[0]; o->all[i] = o->all[0]; continue; }
        const mountain::Look q{kind, static_cast<uint32_t>(seed), wide_ * mount_steep(i), wide_, 0}; const mountain::Placed p(q); const float end_ = mountain::reach(q), low = q.high * .01f; std::array<float, 4> f{end_, -end_, end_, -end_}, a = f; float best = 0;
        const auto take = [](std::array<float, 4>& b, float x, float y) { b[0] = std::min(b[0], x); b[1] = std::max(b[1], x); b[2] = std::min(b[2], y); b[3] = std::max(b[3], y); };
        for (float y = -end_; y <= end_; y += gap) for (float x = -end_; x <= end_; x += gap) { const float z = mount_toe(p, p(x, y)); if (z > best) { best = z; o->top = {x / wide_, y / wide_}; } if (z > q.high * 2e-5f) take(a, x, y); if (z > low) take(f, x, y); }
        const std::array<float, 4> rough_ = f; for (size_t k = 0; k < 4; ++k) { const float out = k % 2 ? 1.f : -1.f; for (float d = gap; d > 0; d -= .5f) { bool any = false; for (float t = rough_[k < 2 ? 2 : 0] - gap; t <= rough_[k < 2 ? 3 : 1] + gap && !any; t += 1.5f) any = mount_toe(p, k < 2 ? p(rough_[k] + out * d, t) : p(t, rough_[k] + out * d)) > low; if (any) { f[k] = rough_[k] + out * d; break; } } } // the net was coarse: its edge to half a metre
        for (size_t k = 0; k < 4; ++k) { o->foot[i][k] = f[k] / wide_; o->all[i][k] = (a[k] + (k % 2 ? gap : -gap)) / wide_; }
    }
    return o;
}
struct MountRead { const float* from = nullptr; size_t row = 0; int x0 = 0, y0 = 0, x1 = 0, y1 = 0, number = 0; }; // a piece of the map's file of heights that is to be in memory before a tick needs it: from the disk it would take the game's time
struct { std::mutex lock; std::condition_variable news; std::vector<std::pair<int, int>> want; std::vector<std::shared_ptr<const MountShape>> kept; std::vector<MountRead> read; std::vector<std::shared_ptr<void>> old; int read_to = 0; std::thread* hand = nullptr; bool runs = false, stop = false; std::atomic<bool> failed{false}; } Quarry; // want: shape and seed, the most urgent first. old: to be thrown away, see mount_throw(). hand: as in saver.inl, never taken apart by itself
void quarry_works() // the helper. It touches nothing of the editor
{
    try { for (;;) {
        std::pair<int, int> next{-1, 0}; MountRead r; std::vector<std::shared_ptr<void>> old; { std::lock_guard g(Quarry.lock); old.swap(Quarry.old); if (!Quarry.read.empty()) { r = Quarry.read.front(); Quarry.read.erase(Quarry.read.begin()); } else if (!Quarry.stop) for (const auto& w : Quarry.want) if (std::none_of(Quarry.kept.begin(), Quarry.kept.end(), [&](const auto& k) { return k->kind == w.first && k->seed == w.second; })) { next = w; break; } if (!r.number && next.first < 0 && old.empty()) { Quarry.runs = false; Quarry.news.notify_all(); return; } }
        old.clear(); if (r.number) { float sum = 0; if (r.from) for (int y = r.y0; y < r.y1; ++y) for (int x = r.x0; x < r.x1; x += 1024) sum += r.from[static_cast<size_t>(y) * r.row + static_cast<size_t>(x)]; static volatile float seen; seen = sum; std::lock_guard g(Quarry.lock); Quarry.read_to = r.number; Quarry.news.notify_all(); continue; } if (next.first < 0) continue;
        auto s = mount_measure(next.first, next.second); std::lock_guard g(Quarry.lock); Quarry.kept.push_back(std::move(s)); if (Quarry.kept.size() > kMountsKept) Quarry.kept.erase(Quarry.kept.begin()); Quarry.news.notify_all();
    } } catch (...) { std::lock_guard g(Quarry.lock); Quarry.runs = false; Quarry.failed = true; Quarry.news.notify_all(); } // no memory: then there are no mountains, but the game goes on
}
void quarry_starts() { { std::lock_guard g(Quarry.lock); if (Quarry.runs || Quarry.failed) return; Quarry.runs = true; } if (Quarry.hand) { Quarry.hand->join(); delete Quarry.hand; Quarry.hand = nullptr; } try { Quarry.hand = new std::thread([] { SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL); quarry_works(); }); } catch (...) { quarry_works(); } }
template <class T> void mount_throw(T& what) // what is not needed any more: thousands of fields take longer to give back than a tick may, so the helper does it
{
    if (what.empty() || Quarry.failed) { what.clear(); return; } auto o = std::make_shared<T>(std::move(what)); what.clear(); { std::lock_guard g(Quarry.lock); Quarry.old.push_back(std::move(o)); } quarry_starts();
}
std::shared_ptr<const MountShape> mount_shape(int kind, int seed) // null: it is not made yet. The last ones asked for are kept, here six, in mountain.hpp eight; both are told, so what is kept here never has to be made again there, in the middle of a tick
{
    std::lock_guard g(Quarry.lock); auto& l = Quarry.kept; const auto a = std::find_if(l.begin(), l.end(), [&](const auto& k) { return k->kind == kind && k->seed == seed; }); if (a == l.end()) return nullptr; std::rotate(a, a + 1, l.end()); mountain::ready(kind, static_cast<uint32_t>(seed)); return l.back();
}

// ---- a mountain with its sizes ----
struct Mount // ready to be seen and to be laid. u, v: metres from its middle, along it and across it
{
    int kind = -1; MountSize size{}; mountain::Placed p; float high = 1, hu = 1, hv = 1, ku = 1, kv = 1, mu = 0, mv = 0, c = 1, e = 0, top[2]{}; std::array<float, 4> all{}; // hu, hv: half its length and width; ku, kv, mu, mv: from there to the shape as mountain.hpp has it; all: how far it reaches at all
    std::array<float, 361> foot{}, coast{}; std::array<float, kMountNet * kMountNet> net{}; std::vector<std::array<float, 4>> line_; // foot: where it begins, by direction, a degree each; 1 is half its length and half its width. coast: the same without the notches, for what lies under water. net: its heights in even rows from one end of its foot to the other. line_: its foot once more, as it is drawn: short pieces from place to place, u, v and u, v
    float own(float u, float v) const { return mount_toe(p, p(u * ku + mu, v * kv + mv)); }
    std::array<float, 2> from(float x, float y) const { return {x * c + y * e, y * c - x * e}; } std::array<float, 2> to(float u, float v) const { return {u * c - v * e, v * c + u * e}; } // from the map's directions to its own, and back
};
template <class V, class F> void mount_level(int n, V value, F piece) // the line where a value is nothing, over a net of n places each way: piece(from i, j, to i, j), i and j counted in places
{
    for (int j = 0; j + 1 < n; ++j) for (int i = 0; i + 1 < n; ++i) { const float a = value(i, j), b = value(i + 1, j), c = value(i, j + 1), d = value(i + 1, j + 1); if ((a < 0) == (b < 0) && (a < 0) == (c < 0) && (a < 0) == (d < 0)) continue; const float x = static_cast<float>(i), y = static_cast<float>(j); float q[4][2]; int k = 0; const auto cut_ = [&](float s, float e, float px, float py, float dx, float dy) { if ((s < 0) == (e < 0)) return; const float t = s / (s - e); q[k][0] = px + dx * t; q[k][1] = py + dy * t; ++k; };
        cut_(a, b, x, y, 1, 0); cut_(b, d, x + 1, y, 0, 1); cut_(c, d, x, y + 1, 1, 0); cut_(a, c, x, y, 0, 1); /* round the square, so that two lines through one square never cross */ if (k == 2) piece(q[0][0], q[0][1], q[1][0], q[1][1]); else if (k == 4) { const bool same_ = (a + b + c + d < 0) == (a < 0); piece(q[0][0], q[0][1], q[same_ ? 1 : 3][0], q[same_ ? 1 : 3][1]); piece(q[2][0], q[2][1], q[same_ ? 3 : 1][0], q[same_ ? 3 : 1][1]); } }
}
float mount_edge(const std::array<float, 361>& l, float a, float b) { const float t = std::atan2(b, a) * 180 / kPi, d = std::clamp(t < 0 ? t + 360 : t, 0.f, 359.99f); const size_t i = static_cast<size_t>(d); return l[i] + (l[i + 1] - l[i]) * (d - static_cast<float>(i)); } // the edge in the direction of a, b
std::shared_ptr<const Mount> mount_made(int kind, const MountSize& q) // null: its shape is not ready yet
{
    const auto s = mount_shape(kind, q.seed); if (!s) return nullptr; const MountFit f = mount_fit(q); auto o = std::make_shared<Mount>(); Mount& m = *o; m.kind = kind; m.size = q; m.high = f.high; m.hu = f.along / 2; m.hv = f.across / 2; m.c = std::cos(q.turn * kPi / 180); m.e = std::sin(q.turn * kPi / 180);
    std::array<float, 4> foot{}, all{}; float w = std::min(f.along, f.across); for (int i = 0; i < 4; ++i) { const float t = std::clamp((f.high / w - mount_steep(0)) / (mount_steep(1) - mount_steep(0)), 0.f, 4.f); const size_t k = std::min(static_cast<size_t>(t), size_t{3}); const float part = t - static_cast<float>(k); for (size_t n = 0; n < 4; ++n) { foot[n] = s->foot[k][n] + (s->foot[k + 1][n] - s->foot[k][n]) * part; all[n] = std::max(std::fabs(s->all[k][n]), std::fabs(s->all[k + 1][n])) * (n % 2 ? 1.f : -1.f); } w = std::min(f.along / (foot[1] - foot[0]), f.across / (foot[3] - foot[2])); } // so wide the shape has to be for the shorter side; the longer one is stretched. That depends on how steep it is, and how steep on the width: after four rounds it stands still
    m.p = mountain::Placed({kind, static_cast<uint32_t>(q.seed), f.high, w, 0}); m.ku = (foot[1] - foot[0]) * w / f.along; m.kv = (foot[3] - foot[2]) * w / f.across; m.mu = (foot[0] + foot[1]) / 2 * w; m.mv = (foot[2] + foot[3]) / 2 * w; for (size_t n = 0; n < 4; ++n) m.all[n] = (all[n] * w - (n < 2 ? m.mu : m.mv)) / (n < 2 ? m.ku : m.kv); m.top[0] = (s->top[0] * w - m.mu) / m.ku; m.top[1] = (s->top[1] * w - m.mv) / m.kv;
    const float low = m.high * .01f; for (size_t i = 0; i < 360; ++i) { const float a = static_cast<float>(i) * kPi / 180, x = std::cos(a), y = std::sin(a); const auto in = [&](float t) { return m.own(x * t * m.hu, y * t * m.hv) >= low; }; float t = 1 / std::max(std::fabs(x), std::fabs(y)) + .03f, was = t; while (t > .02f && !in(t)) { was = t; t -= .0125f; } for (int n = 0; n < 5; ++n) { const float h = (t + was) / 2; (in(h) ? t : was) = h; } m.foot[i] = t; } m.foot[360] = m.foot[0];
    std::array<float, 360> hull{}; for (size_t i = 0; i < 360; ++i) for (size_t k = 0; k <= 120; ++k) { const float turn = std::fabs(static_cast<float>(k) - 60) * kPi / 180; hull[i] = std::max(hull[i], m.foot[(i + k + 300) % 360] - turn); } for (size_t i = 0; i < 360; ++i) { float sum = 0, all_ = 0; for (size_t k = 0; k <= 24; ++k) { const float g = 1 + std::cos((static_cast<float>(k) - 12) * kPi / 12); sum += g * hull[(i + k + 348) % 360]; all_ += g; } m.coast[i] = sum / all_; } m.coast[360] = m.coast[0]; // no notch deeper than it is wide, then rounded: else every valley would go on as a fold down to the sea floor
    for (int j = 0; j < kMountNet; ++j) for (int i = 0; i < kMountNet; ++i) m.net[static_cast<size_t>(j * kMountNet + i)] = m.own((static_cast<float>(i) * 2 / (kMountNet - 1) - 1) * m.hu, (static_cast<float>(j) * 2 / (kMountNet - 1) - 1) * m.hv);
    constexpr int fine = 65; static std::array<float, fine * fine> z; const auto at_ = [](float i) { return (i * 2 / (fine - 1) - 1) * 1.02f; }; for (int j = 0; j < fine; ++j) for (int i = 0; i < fine; ++i) z[static_cast<size_t>(j * fine + i)] = m.own(at_(static_cast<float>(i)) * m.hu, at_(static_cast<float>(j)) * m.hv) - low; mount_level(fine, [](int i, int j) { return z[static_cast<size_t>(j * fine + i)]; }, [&](float a, float b, float c, float d) { m.line_.push_back({at_(a) * m.hu, at_(b) * m.hv, at_(c) * m.hu, at_(d) * m.hv}); });
    std::vector<size_t> of(m.line_.size()), many(of.size()); std::unordered_map<uint64_t, size_t> met; const auto first_of = [&](size_t i) { while (of[i] != i) i = of[i] = of[of[i]]; return i; }; for (size_t i = 0; i < of.size(); ++i) { of[i] = i; for (const size_t e : {size_t{0}, size_t{2}}) { const uint64_t k = static_cast<uint64_t>(std::bit_cast<uint32_t>(m.line_[i][e])) << 32 | std::bit_cast<uint32_t>(m.line_[i][e + 1]); if (const auto old_ = met.try_emplace(k, i); !old_.second) of[first_of(i)] = first_of(old_.first->second); } }
    for (size_t i = 0; i < of.size(); ++i) ++many[first_of(i)]; size_t n = 0; for (size_t i = 0; i < of.size(); ++i) if (many[first_of(i)] >= 14) m.line_[n++] = m.line_[i]; m.line_.resize(n); return o; // small rings beside it, a few metres of land each, only look like dirt
}

// ---- in the sea ----
struct MountSeat { bool wet = false; float belt = 0, fall = kShelf, skirt = 0; }; // wet: there is water under it, so it gets a beach all round like a new island's: so broad, then so steeply down, over so many metres
template <class F> MountSeat mount_seat(const Mount& m, float x, float y, F land) // land(x, y): how high it is there
{
    MountSeat o; o.belt = std::clamp(std::min(m.hu, m.hv) * .1f, 3.f, 44.f); float low = 9e9f, deep = 0; const auto look = [&](float u, float v) { const auto [a, b] = m.to(u, v); return land(x + a, y + b); };
    for (size_t i = 0; i < 360; i += 15) { const float a = static_cast<float>(i) * kPi / 180, u = std::cos(a) * m.hu * m.coast[i], v = std::sin(a) * m.hv * m.coast[i], far_ = std::max(1.f, std::hypot(u, v)); for (const float part : {.05f, .35f, .7f, 1.f}) low = std::min(low, look(u * part, v * part)); for (const float out : {o.belt, 110.f, 260.f}) deep = std::min(deep, look(u * (1 + out / far_), v * (1 + out / far_))); }
    o.wet = low < -.5f; deep = std::min(deep, low); if (!o.wet) return o; o.fall = std::max(kShelf, -deep / 400); o.skirt = o.belt + (8 - deep) / o.fall * 1.3f; return o;
}
float mount_beach(const Mount& m, const MountSeat& t, float u, float v) // how high the ground has to be there for it: level under the mountain, a beach round it, then down
{
    const float a = u / m.hu, b = v / m.hv, q = std::hypot(a, b); if (q < .05f) return t.belt * .05f; const float in_ = (mount_edge(m.coast, a, b) - q) * q / std::hypot(a / m.hu, b / m.hv) + t.belt; return in_ < 0 ? in_ * t.fall : std::min(in_, t.belt) * .05f; // from its share of the way to metres: right at the edge, near enough farther out
}
float mount_floor(float z, float beach) { const float w = std::clamp(z * -.2f, 0.f, 8.f), d = w - std::fabs(z - beach); return std::max(z, beach) + (d > 0 ? d * d / (4 * w) : 0); } // the higher one of both. Where the slope meets the sea floor it bends softly, the deeper the softer
template <class F> float mount_share(const Mount& m, const MountSeat& t, float x, float y, F land) // the beach lifts it: so much of its own height makes its top stand as high over the sea as it should
{
    if (!t.wet) return 1; const auto [a, b] = m.to(m.top[0], m.top[1]); const float z = land(x + a, y + b); return std::clamp((std::max(z, 0.f) + m.high - mount_floor(z, mount_beach(m, t, m.top[0], m.top[1]))) / m.high, .1f, 1.f);
}

// ---- laying it down ----
struct MountPart { int fi = 0, fj = 0; std::unique_ptr<Field> up, low; float top = 0, room = 9e9f; Stroke::node_type was; Fields::node_type is; }; // one field of it. up: the mountain there, low: what the ground needs under it; top: the highest of it, room: how much of its height the land can take. was: the field before, is: a field nobody had touched yet
struct MountJob { std::optional<StoneStroke> stone; /* the rock painted by hand as it was before, where the mountain is all stone */ bool stony = false; std::shared_ptr<const Mount> m; int kind = 0; MountSize size{}; float x = 0, y = 0, k = 1; MountSeat seat; int step = 0, number = 0; size_t at = 0; std::vector<MountPart> l; Stroke was; bool lower = false; }; // step: 0 its shape is still made, 1 its land is read from the disk, 2 it is worked out, 3 it is laid, 4 it becomes stone all over
struct { std::deque<MountJob> jobs; std::shared_ptr<const Mount> now_, laid; float at[3]{}, from[7]{}, laid_at[2]{}, top = 0; bool have = false, rest = false, lower = false, off = false; double laid_since = 0, put_since = 0; int number = 0, kind = 0; MountSize last{}; uint32_t edits = 0; } Mo; // now_: the one in the hand, at: where it was seen last, have: it was, off: a part of it was over the end of the map; rest: one was just set down, the next one is not seen before the mouse or the camera goes on, from: where they were then; laid: the last one, until the land shows it; last: its sizes, and how many edits there were then, for Undo
bool mount_shut(int fi, int fj) // is any place of this field not wholly open? As shut_near(), only that half open counts too
{
    const Island& i = g_isle; const int x = fi * 64 - i.x0, y = fj * 64 - i.y0; if (x < 0 || y < 0 || x + 64 > i.w || y + 64 > i.h) return true; if (!i.allow) return false;
    for (int b = (y - 2) / 4 - 1; b <= (y + 64) / 4 + 1; ++b) for (int a = (x - 2) / 4 - 1; a <= (x + 64) / 4 + 1; ++a) if (i.allow[static_cast<size_t>(std::clamp(b, 0, i.ah - 1)) * static_cast<size_t>(i.aw) + static_cast<size_t>(std::clamp(a, 0, i.aw - 1))] != 255) return true; return false;
}
constexpr const char* kMountEnd = "That is too close to the end of the map";
bool mount_inside(const Mount& m, float x, float y) // all of its foot lies on the map
{
    const Island& i = g_isle; for (size_t k = 0; k < 360; k += 6) { const float a = static_cast<float>(k) * kPi / 180; const auto [u, v] = m.to(std::cos(a) * m.hu * m.foot[k] * 1.06f, std::sin(a) * m.hv * m.foot[k] * 1.06f); if (x + u < static_cast<float>(i.x0) + 8 || y + v < static_cast<float>(i.y0) + 8 || x + u > static_cast<float>(i.x0 + i.w) - 8 || y + v > static_cast<float>(i.y0 + i.h) - 8) return false; } return true;
}
std::array<float, 4> mount_box_of(const Mount& m, const MountSeat& t) // how far it reaches, in its own directions
{
    std::array<float, 4> o = m.all; if (t.wet) o = {std::min(o[0], -m.hu - t.skirt), std::max(o[1], m.hu + t.skirt), std::min(o[2], -m.hv - t.skirt), std::max(o[3], m.hv + t.skirt)}; return o;
}
void mount_reads(MountJob& j) // its land is brought into memory
{
    j.number = ++Mo.number; MountRead r; r.number = j.number; const Island& i = g_isle; const float far_ = std::hypot(j.m->hu, j.m->hv) + 500; if (i.heights) { r.from = i.heights; r.row = static_cast<size_t>(i.w); r.x0 = std::clamp(static_cast<int>(j.x - far_) - i.x0, 0, i.w); r.x1 = std::clamp(static_cast<int>(j.x + far_) - i.x0, 0, i.w); r.y0 = std::clamp(static_cast<int>(j.y - far_) - i.y0, 0, i.h); r.y1 = std::clamp(static_cast<int>(j.y + far_) - i.y0, 0, i.h); }
    { std::lock_guard g(Quarry.lock); if (!r.from) { Quarry.read_to = r.number; return; } Quarry.read.push_back(r); } quarry_starts();
}
void mount_fields(MountJob& j) // which fields it lies on
{
    const Mount& m = *j.m; j.seat = mount_seat(m, j.x, j.y, height); j.k = mount_share(m, j.seat, j.x, j.y, height); const std::array<float, 4> b = mount_box_of(m, j.seat); float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; for (const float u : {b[0], b[1]}) for (const float v : {b[2], b[3]}) { const auto [x, y] = m.to(u, v); x0 = std::min(x0, j.x + x); x1 = std::max(x1, j.x + x); y0 = std::min(y0, j.y + y); y1 = std::max(y1, j.y + y); }
    for (int fj = down(static_cast<int>(std::floor(y0))); fj <= down(static_cast<int>(std::ceil(y1))); ++fj) for (int fi = down(static_cast<int>(std::floor(x0))); fi <= down(static_cast<int>(std::ceil(x1))); ++fi) { const auto [u, v] = m.from(static_cast<float>(fi * 64) + 31.5f - j.x, static_cast<float>(fj * 64) + 31.5f - j.y); if (std::hypot(std::max({b[0] - u, 0.f, u - b[1]}), std::max({b[2] - v, 0.f, v - b[3]})) > 45.5f) continue; j.l.emplace_back(); j.l.back().fi = fi; j.l.back().fj = fj; }
}
void mount_look(const MountJob& j, MountPart& p) // one field is worked out, nothing is changed. Several run beside each other
{
    const Mount& m = *j.m; const auto f = g_change.find(key(p.fi, p.fj)); const Field* const has = f == g_change.end() ? nullptr : &f->second; const bool shut = mount_shut(p.fi, p.fj);
    for (int b = 0; b < 64; ++b) for (int a = 0; a < 64; ++a) {
        const int x = p.fi * 64 + a, y = p.fj * 64 + b; const size_t n = static_cast<size_t>(b * 64 + a); const auto [u, v] = m.from(static_cast<float>(x) - j.x, static_cast<float>(y) - j.y); float h = m.own(u, v), g = 0; if (h < m.high * 2e-5f) h = 0; if (h <= 0 && !j.seat.wet) continue; p.top = std::max(p.top, h); const float z = base_at(x, y) + (has ? (*has)[n] : 0.f);
        if (j.seat.wet && z < 3) g = mount_floor(z, mount_beach(m, j.seat, u, v)) - z; if (shut) { const float open = allow_at(x, y); h *= open; g *= open; } if (h <= 0 && g <= 0) continue; if (h > m.high * .5f) p.room = std::min(p.room, (kLandTop - z - g) / h);
        if (!p.up) p.up = std::make_unique<Field>(); (*p.up)[n] = h; if (g > 0) { if (!p.low) p.low = std::make_unique<Field>(); (*p.low)[n] = g; }
    }
}
void mount_lay(const MountJob& j, MountPart& p) // one field is laid, and what it was is kept. Only its upper half decides how high the whole can be; where its foot goes up an old mountain that is nearly as high as the land can be, that one gets a round top, never a flat one
{
    const int64_t k = key(p.fi, p.fj); const auto f = g_change.find(k); Fields fresh; Field* to = f == g_change.end() ? nullptr : &f->second; if (!to) { to = &fresh.try_emplace(k).first->second; to->fill(0); } { Stroke one; one.emplace(k, *to); p.was = one.extract(one.begin()); }
    for (size_t n = 0; n < to->size(); ++n) { const float d = (*p.up)[n] * j.k + (p.low ? (*p.low)[n] : 0.f); if (d <= 0) continue; const float z = base_at(p.fi * 64 + static_cast<int>(n & 63), p.fj * 64 + static_cast<int>(n >> 6)) + (*to)[n], t = z + d; if (t < kLandTop - 4) { (*to)[n] += d; continue; } if ((*p.up)[n] > j.m->high * .5f) { (*to)[n] += std::min(d, std::max(0.f, kLandTop - z)); continue; } const float near_ = std::max(0.f, 4 - std::fabs(t - kLandTop)); (*to)[n] += std::max(0.f, std::min(t, kLandTop) - near_ * near_ / 16 - z); }
    if (!fresh.empty()) p.is = fresh.extract(fresh.begin()); if (!j.stony) p.up.reset(); p.low.reset();
}
void mount_stone(MountJob& j, MountPart* l, size_t n) // these fields have the mountain on them already: its own land becomes the rock that is picked, as Raise does it. The beach round one in the sea stays sand
{
    StoneField* to[16]{}; std::array<uint8_t, 64 * 64>* gone[16]{}; std::swap(g_stroke_stone, j.stone); for (size_t i = 0; i < n; ++i) to[i] = &touch_stone(l[i].fi, l[i].fj), gone[i] = &over_stone(l[i].fi, l[i].fj); std::swap(g_stroke_stone, j.stone);
    side_by_side(static_cast<int>(n), [&](int i) { const Field& up = *l[i].up; for (size_t q = 0; q < up.size(); ++q) if (const float d = up[q] * j.k; d > .01f) (*to[i])[q] = stoned((*to[i])[q], g_rock.kind + 1, 1 - std::exp(-d / kStoneRise), (*gone[i])[q]); l[i].up.reset(); });
}
void mount_tiles(const MountJob& j) // the ground that has to follow: what lies on its fields and right beside them, each piece asked for once and not nine times
{
    if (j.l.empty()) return; int i0 = INT_MAX, j0 = INT_MAX, i1 = INT_MIN, j1 = INT_MIN; for (const MountPart& p : j.l) { i0 = std::min(i0, p.fi - 1); i1 = std::max(i1, p.fi + 1); j0 = std::min(j0, p.fj - 1); j1 = std::max(j1, p.fj + 1); }
    const size_t w = static_cast<size_t>(i1 - i0 + 1); std::vector<uint8_t> asked(w * static_cast<size_t>(j1 - j0 + 1), 0); for (const MountPart& p : j.l) for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) if (uint8_t& q = asked[static_cast<size_t>(p.fj + b - j0) * w + static_cast<size_t>(p.fi + a - i0)]; !q) { q = 1; tiles_round(static_cast<float>((p.fi + a) * 64 + 32), static_cast<float>((p.fj + b) * 64 + 32), 29, wait_for); }
}
size_t g_mount_undo = 40000; // so many fields of land may lie in the steps for Undo, 650 MB
void mount_room() // Undo keeps two hundred steps, and a big mountain is 40 MB of them: that would be all the memory there is. So the oldest steps go when it gets too much, never the newest
{
    size_t all = 0, old = 0; for (const Step& s : g_undo) all += s.land.size(); while (all > g_mount_undo && old + 1 < g_undo.size()) { all -= g_undo[old].land.size(); mount_throw(g_undo[old++].land); } g_undo.erase(g_undo.begin(), g_undo.begin() + static_cast<ptrdiff_t>(old));
}
void mount_done(MountJob& j) // all of it is there: the same as at the end of a stroke with Raise, so roads, lakes, things and plants do what they always do when the land comes up under them
{
    end_stroke(); mount_throw(g_redo); g_redo.reserve(g_undo.capacity()); g_stroke = std::move(j.was); g_stroke_stone = std::move(j.stone); g_uproots = true; end_stroke(); mount_room(); g_worked[0] = j.x; g_worked[1] = j.y; g_worked[2] = 1; mount_tiles(j);
    Mo.laid = j.m; Mo.laid_at[0] = j.x; Mo.laid_at[1] = j.y; Mo.laid_since = now(); Mo.kind = j.kind; Mo.last = j.size; Mo.edits = g_edits; if (j.lower) say("The land can't be higher than " + length(kLandTop) + ", so it is " + length(j.k * j.m->high) + " high", kYellow, 6); else say("There is your mountain!", kAccent); log("[Sculptor] a mountain: %s, %.0f m high, %.0f by %.0f m, %zu fields", kMountKind[j.kind], j.k * j.m->high, j.m->hu * 2, j.m->hv * 2, j.l.size());
}
bool mount_waits(MountJob& j) // is something still made for it, or read?
{
    if (!j.m) { j.m = mount_made(j.kind, j.size); if (!j.m) return true; } if (j.step == 0) { mount_reads(j); j.step = 1; } if (j.step > 1) return false; { std::lock_guard g(Quarry.lock); if (Quarry.read_to < j.number && !Quarry.failed) return true; } mount_fields(j); j.step = 2; return false;
}
void mount_go(double ms) // on with the first one, for about so long
{
    const double t0 = now(); while (!Mo.jobs.empty()) {
        MountJob& j = Mo.jobs.front(); if (mount_waits(j)) return; if (j.step == 2 && !j.at && !mount_inside(*j.m, j.x, j.y)) { say(kMountEnd, kRed); Mo.jobs.pop_front(); continue; } // one that was clicked before its shape was there
        const size_t n = std::min(j.l.size() - j.at, size_t{16}); MountPart* const l = j.l.data() + j.at; if (j.step == 4) mount_stone(j, l, n); else if (j.step == 2) side_by_side(static_cast<int>(n), [&](int i) { mount_look(j, l[i]); }); else { side_by_side(static_cast<int>(n), [&](int i) { mount_lay(j, l[i]); }); for (size_t i = 0; i < n; ++i) { j.was.insert(std::move(l[i].was)); if (!l[i].is.empty()) g_change.insert(std::move(l[i].is)); } } j.at += n;
        if (j.at >= j.l.size()) {
            if (j.step == 3 && j.stony) { j.step = 4; j.at = 0; } else if (j.step >= 3) { mount_done(j); Mo.jobs.pop_front(); } else { float top = 0, room = 9e9f; for (const MountPart& p : j.l) { top = std::max(top, p.top); room = std::min(room, p.room); } std::erase_if(j.l, [](const MountPart& p) { return !p.up; }); if (top > 0) j.k *= j.m->high / top; /* its tip lies between two places of the land: a small one would be too low */ if (room < j.k) { j.lower = room < j.k * .99f; j.k = room; }
                if (j.l.empty() || j.k < .1f) { say(j.l.empty() ? "That land is locked" : "The land here is as high as it can be", kRed, 5); mount_throw(j.l); Mo.jobs.pop_front(); } else { j.step = 3; j.at = 0; j.stony = g_stone_up && g_ground_look.known; } } }
        if (now() - t0 > ms) return;
    }
}
void mount_wishes() // which shapes are wanted: the one that waits to be laid, the one in the hand, the one after it, and the other three, so that a click on them shows them at once
{
    std::vector<std::pair<int, int>> l; const auto add = [&](int k, int s) { if (l.size() < kMountsKept && std::find(l.begin(), l.end(), std::pair{k, s}) == l.end()) l.emplace_back(k, s); }; for (const MountJob& j : Mo.jobs) if (!j.m) { add(j.kind, j.size.seed); break; }
    if (g_open && mount_on()) { add(g_mount.kind, mount_size().seed); add(g_mount.kind, mount_size().seed + 1); for (int k = 0; k < mountain::Kinds; ++k) add(k, g_mount.l[static_cast<size_t>(k)].seed); } bool all = true; for (size_t i = l.size(); i-- > 0;) all = mount_shape(l[i].first, l[i].second) && all; if (all) return; { std::lock_guard g(Quarry.lock); Quarry.want = std::move(l); } quarry_starts();
}
void mount_rest() // something else is about to happen: the rest of them at once
{
    while (!Mo.jobs.empty()) { mount_go(1e12); if (Mo.jobs.empty()) return; mount_wishes(); std::unique_lock g(Quarry.lock); if (Quarry.failed) { Mo.jobs.clear(); return; } Quarry.news.wait_for(g, std::chrono::milliseconds(20)); }
}
void mount_tick()
{
    if (!g_open || !mount_on()) { mount_rest(); Mo.have = Mo.rest = false; return; } mount_wishes(); if (Quarry.failed) Mo.jobs.clear(); if (!Mo.jobs.empty()) mount_go(kMountTick);
}
void mount_end() { mount_rest(); { std::lock_guard g(Quarry.lock); Quarry.stop = true; } if (Quarry.hand) { Quarry.hand->join(); delete Quarry.hand; Quarry.hand = nullptr; } Quarry.stop = false; } // the plugin goes

// ---- the hand ----
std::shared_ptr<const Mount> mount_now() // the one in the hand; until its shape is there, the one before
{
    if (!Mo.now_ || Mo.now_->kind != g_mount.kind || !(Mo.now_->size == mount_size())) if (auto m = mount_made(g_mount.kind, mount_size())) Mo.now_ = std::move(m); return Mo.now_;
}
void mount_other(int by) { int& s = mount_size().seed; s = (s + by + 999998) % 999999 + 1; Mo.rest = false; settings_changed(); } // another mountain of the same shape, or the one before
bool mount_rests() // one was just set down here: the next one is not seen before the mouse goes on
{
    const float* const f = Mo.from; if (Mo.rest && (std::hypot(E.mx - f[0], E.my - f[1]) > 40 * std::max(.6f, g_view_h / 1080) || std::hypot(E.x - f[2], E.y - f[3], E.z - f[4]) > std::min(mount_size().along, mount_size().across) / 6 || std::fabs(std::remainder(E.turn - f[5], 2 * kPi)) + std::fabs(E.tilt - f[6]) > .08f)) Mo.rest = false; return Mo.rest; // not by the place under the mouse: that one moves by itself, for the land comes up
}
void mount_click(float x, float y)
{
    if ((mount_rests() && now() - Mo.put_since < 600) || Mo.jobs.size() >= kMountsWait) return; /* a double click is one click */ if (allow_at(static_cast<int>(std::floor(x)), static_cast<int>(std::floor(y))) == 0) { say("That land is locked", kRed); return; } MountJob j; j.kind = g_mount.kind; j.size = mount_size(); j.x = x; j.y = y; if (const auto m = mount_now(); m && m->kind == j.kind && m->size == j.size) j.m = m; if (j.m && !mount_inside(*j.m, x, y)) { say(kMountEnd, kRed); return; }
    Mo.jobs.push_back(std::move(j)); mount_other(1); Mo.rest = true; Mo.put_since = now(); const float f[7] = {E.mx, E.my, E.x, E.y, E.z, E.turn, E.tilt}; std::memcpy(Mo.from, f, sizeof f);
}
float mount_round(float v) { const float a = v < 50 ? 1.f : v < 200 ? 5.f : v < 1000 ? 10.f : 50.f; return std::round(v / a) * a; } // finer steps for small ones
float mount_part(float t, float low, float most) { return t <= 0 ? low : t >= 1 ? most : std::clamp(mount_round(low * std::pow(most / low, t)), low, most); } // t: 0 to 1 along a bar
bool mount_bar(int id) { return id >= IdMountHigh && id <= IdMountTurn; }
float mount_slides(int id) { const MountSize& q = mount_size(); if (id == IdMountTurn) return q.turn / 355; return id == IdMountHigh ? std::log(q.high / kMountLow) / std::log(kMountHigh / kMountLow) : std::log((id == IdMountLong ? q.along : q.across) / kMountSmall) / std::log(kMountMost / kMountSmall); }
bool mount_slide(int id, float t) // a bar was moved
{
    if (!mount_bar(id)) return false; MountSize& q = mount_size(); t = std::clamp(t, 0.f, 1.f); if (id == IdMountTurn) q.turn = std::round(t * 71) * 5; else if (id == IdMountHigh) q.high = mount_part(t, kMountLow, kMountHigh); else (id == IdMountLong ? q.along : q.across) = mount_part(t, kMountSmall, kMountMost); Mo.rest = false; settings_changed(); return true;
}
bool mount_home(int id) // and by a double click it is back where it began
{
    if (!mount_bar(id)) return false; MountSize& q = mount_size(); const MountSize& is = kMountUsual[static_cast<size_t>(g_mount.kind)]; if (id == IdMountTurn) q.turn = is.turn; else if (id == IdMountHigh) q.high = is.high; else if (id == IdMountLong) q.along = is.along; else q.across = is.across; Mo.rest = false; settings_changed(); return true;
}
void mount_turn(float by, bool even) { float& a = mount_size().turn; a = std::fmod((even ? std::round((a + by) / 5) * 5 : a + by) + 720, 360.f); Mo.rest = false; settings_changed(); } // even: a push of a key or a notch of the wheel goes on to the next five degrees, so that one gets back to where one was
float mount_next(float v, float low, float most, float by) { return mount_part((std::round(std::log(v / low) / std::log(most / low) * 25) + by) / 25, low, most); } // the next size for a notch of the wheel: always the same 25 from the least to the most, so that up and down again is the same size
void mount_wheel(float v, bool ctrl, bool alt, bool shift) // the whole of it larger or smaller, higher with Ctrl, turned with Shift
{
    if (alt) return; MountSize& q = mount_size(); if (shift) { mount_turn(v * 5, true); return; } if (ctrl) { q.high = mount_next(q.high, kMountLow, kMountHigh, v); Mo.rest = false; settings_changed(); return; }
    float& longer = q.along < q.across ? q.across : q.along; float& other = q.along < q.across ? q.along : q.across; const float want = std::max(mount_next(longer, kMountSmall, kMountMost, v), std::min(kMountMost, kMountSmall * std::min(1 / kMountThin, longer / other))); other = std::max(kMountSmall, other * want / longer); longer = want; Mo.rest = false; settings_changed(); // its longer side is a round number, the other one keeps its share
}
bool mount_key(int b) { if (b == BTurnLeft || b == BTurnRight) mount_turn(b == BTurnLeft ? 5.f : -5.f, true); else if (b == BNext || b == BPrev) mount_other(b == BNext ? 1 : -1); else return false; return true; }
bool turns_now() { return in_hand() || mount_on(); } void turn_it(float by) { if (mount_on()) mount_turn(by, false); else turn_things(by); } // is there something the turning keys turn?
void menu_close();
bool mount_act(int id) // the buttons of its page. Undo gives the last one back into the hand, the very same: it stood a little too far to the left, and one wants it again
{
    if (id == IdUndo) { mount_rest(); if (Mo.edits && Mo.edits == g_edits && !g_undo.empty()) { g_mount.l[static_cast<size_t>(Mo.kind)].seed = Mo.last.seed; Mo.edits = 0; Mo.rest = false; Mo.laid.reset(); settings_changed(); } return false; }
    if (id != IdMountNew && (id < IdMountKind || id >= IdMountEnd)) return false; menu_close(); if (id == IdMountNew) mount_other(1); else { g_mount.kind = id - IdMountKind; Mo.rest = false; settings_changed(); } return true;
}
template <class F> void mount_lines(F put_) // for the settings
{
    char t[120]; std::snprintf(t, sizeof t, "%d", g_mount.kind); put_("tool_mountain", t); for (size_t i = 0; i < g_mount.l.size(); ++i) { const MountSize& q = g_mount.l[i]; std::snprintf(t, sizeof t, "%.0f,%.0f,%.0f,%.0f,%d", q.high, q.along, q.across, q.turn, q.seed); put_(kMountKey[i], t); }
}
void mount_read(const std::function<std::vector<float>(const char*)>& of)
{
    if (const auto q = of("tool_mountain"); q.size() == 1) g_mount.kind = static_cast<int>(std::clamp(q[0], 0.f, static_cast<float>(mountain::Kinds) - 1)); for (size_t i = 0; i < g_mount.l.size(); ++i) if (const auto q = of(kMountKey[i]); q.size() == 5) g_mount.l[i] = {std::clamp(q[0], kMountLow, kMountHigh), std::clamp(q[1], kMountSmall, kMountMost), std::clamp(q[2], kMountSmall, kMountMost), std::fmod(std::clamp(q[3], 0.f, 360.f), 360.f), static_cast<int>(std::clamp(q[4], 1.f, 999999.f))};
}
