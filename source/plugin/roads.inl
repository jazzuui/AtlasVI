// roads.inl: the roads one draws: points, bends, heights, junctions, roundabouts; the ground that fits itself to them; reading and writing plan.json. No drawing on the screen here.

struct Bend { float at[3]{}, in[3]{}, out[3]{}; bool straight = false, made = false; float dam = 0, ramp = 0; int cut = 0; }; // a point of a road and its two handles, relative to it; cut, only at an end: the road was cut in two here, both ends have the same number (below zero: at a point it had before), so that the two can be one again (one_again in pick.inl); dam: so far it was raised from where it would lie on the land, or sunk (below zero); made: the editor put it in, where a road that was raised or sunk leaves its ramp; ramp, only at an end: how much more the road was raised than this end (all three: rise.inl); straight: the road runs in straight lines to it and from it
struct Stretch { float until; int kind; };                   // up to this share of the length: 0 on the ground, 1 bridge, 2 tunnel
constexpr const char* kKind[] = {"ground", "bridge", "tunnel"};
constexpr const char* kPier[] = {"square", "rounded", "columns"}; constexpr const char* kLampKey[] = {"none", "warm", "white", "walls"}; constexpr float kSlim = .5f, kStout = 2.5f; /* the size of its pillars, 1: as they are */ inline float stout_of(float v) { return std::clamp(std::round(v * 20) / 20, kSlim, kStout); } constexpr float kPierLeast = 10, kPierGap = 28, kPierMost = 100; /* metres from one pillar to the next, and as it is */ inline float apart_of(float v) { return std::clamp(std::round(v), kPierLeast, kPierMost); } struct Look { int there = 1, back = 1; float lane = 3.5f, mid = 0, shoulder = 1; int surface = 0; bool traffic = true; int sits = 0; bool round = false, walk = false; float tall = 7; /* its tunnels: a half oval, sidewalks, how high they are inside */ int lamps = 1; /* and what lights them (lamps.inl); 0: nothing */ int pier = 0; int walks = 0; float walk_wide = 2; /* sidewalks beside it where it lies on the land: 1 on its right, 2 on its left */ bool foot = false; /* it is a sidewalk of its own: slabs between two kerb stones */ float stout = 1, apart = kPierGap; /* its pillars where it is a bridge: square, with round ends, round columns; how big, how far apart */ float side() const { return walk ? 1.8f : .5f; } /* from the edge of the road to a tunnel's wall */ float width() const { return static_cast<float>(there + back) * lane + mid + 2 * shoulder; } bool path() const { return there + back == 1 && shoulder < .4f && !foot; } /* for feet and bikes: no lines, no wheel tracks */ bool walked() const { return foot || (path() && width() < 5.1f); } }; // sits: 0 by its height (plans from before there was a choice), 1 on the ground: the land comes along, 2 a bridge: the land stays
constexpr float kWalkLeast = 1, kWalkMost = 5; constexpr const char* kWalkSide[] = {"right", "left", "both"}; bool walk_on(const Look& k, bool left) { return (k.walks & (left ? 2 : 1)) != 0; } float walk_out(const Look& k) { return k.walks ? k.walk_wide : 0; } // so much wider its land is
enum Sits { ByHeight, OnGround, AsBridge, Through /* as evenly as can be from end to end: through the hills as a tunnel, over the valleys as a bridge */ };
struct Surface { const char* name; const char* key; float r, g, b; }; constexpr Surface kSurface[] = {{"Asphalt", "asphalt", .13f, .14f, .16f}, {"Worn", "worn asphalt", .25f, .25f, .25f}, {"Concrete", "concrete", .52f, .51f, .48f}, {"Gravel", "gravel", .47f, .42f, .35f}, {"Dirt", "dirt", .43f, .30f, .19f}, {"Brick", "brick", .52f, .27f, .21f}, {"Cobblestone", "cobblestone", .42f, .41f, .39f}, {"Mossy cobblestone", "mossy cobblestone", .36f, .40f, .30f}}; constexpr int Surfaces = 8, kCobbles = 6, kMossy = 7; constexpr int tile_of(int s) { return s == kMossy ? kCobbles : s; } /* moss is a switch of the cobblestone, no button of its own */ constexpr Folder kRoadFolder[] = {{"Asphalt", 2, {0, 1}}, {"Stone", 3, {2, 5, 6}}, {"Natural", 2, {3, 4}}}; constexpr int RoadFolders = 3; constexpr bool loose(int s) { return s == 3 || s == 4; } constexpr bool no_deck(int s) { return loose(s) || tile_of(s) == kCobbles; } constexpr int top_of(int s, int kind) { return kind == 1 && no_deck(s) ? 2 : s; } // nobody lays gravel, dirt or cobblestone on a bridge: its deck is concrete
struct Node { int id = 0; float at[3]{}; bool ring = false; int surface = 0; float radius = 22; int lanes = 1; int old = -1; float dam = 0; float turn = 0; /* a turning circle: paved all over, so far from its middle to its edge */ }; // dam: how far a roundabout was raised, as in Bend; old: the old road (its index) that is met here; surface: what a roundabout is made of
struct Way { int id = 0; std::string name, style; std::vector<int> replaces; int from = 0, to = 0; std::vector<Bend> p; std::vector<Stretch> parts; Look look; bool told = true; }; // told: what it did to the land is known, all of it (dug.inl). Not so for the roads of maps from before 1.15.0
struct Roads { std::vector<Node> nodes; std::vector<Way> ways; std::vector<int> removed; int next = 1; } g_roads;
struct Guide { int index; float width; std::vector<std::array<float, 3>> p; }; std::vector<Guide> g_guides; // the old plan, only to look at

bool pad(const Node& n) { return n.ring || n.turn > 0; } // something round lies there, with land of its own: a roundabout or a turning circle
float pad_half(const Node& n) { float more = 0; for (const Way& w : g_roads.ways) if (w.from == n.id || w.to == n.id) more = std::max(more, walk_out(w.look)); return n.turn > 0 ? n.turn + .7f + more : n.radius + static_cast<float>(n.lanes) * 2.2f + more; } // so far from its middle
constexpr float kTurnLeast = 5, kTurnMost = 25, kTurnUsual = 9, kTurnMore = 1.5f; // how big a turning circle can be, and so much wider than the half of its road at least
Node* node(int id) { for (Node& n : g_roads.nodes) if (n.id == id) return &n; return nullptr; }
Way* way(int id) { for (Way& w : g_roads.ways) if (w.id == id) return &w; return nullptr; }
float flat(const float* a, const float* b) { return std::hypot(a[0] - b[0], a[1] - b[1]); }
void curve(const Bend& a, const Bend& b, float t, float* o)
{
    const float u = 1 - t, k0 = u * u * u, k1 = 3 * u * u * t, k2 = 3 * u * t * t, k3 = t * t * t;
    for (int i = 0; i < 3; ++i) o[i] = k0 * a.at[i] + k1 * (a.at[i] + a.out[i]) + k2 * (b.at[i] + b.in[i]) + k3 * b.at[i];
}
struct Dot { float at[3]; float s; float side[2]; int seg; float t; }; // a place on a road: where, how far along, which way is left
std::vector<Dot> dots(const std::vector<Bend>& p, float step_)
{
    std::vector<Dot> o; float s = 0;
    for (size_t i = 0; i + 1 < p.size(); ++i) {
        float len = 0, a[3], b[3]; std::memcpy(a, p[i].at, 12); for (int k = 1; k <= 12; ++k) { curve(p[i], p[i + 1], static_cast<float>(k) / 12, b); len += flat(a, b); std::memcpy(a, b, 12); }
        const int n = std::clamp(static_cast<int>(std::ceil(len / step_)), 1, 400);
        for (int k = i ? 1 : 0; k <= n; ++k) { Dot d{}; d.seg = static_cast<int>(i); d.t = static_cast<float>(k) / static_cast<float>(n); curve(p[i], p[i + 1], d.t, d.at); if (!o.empty()) s += flat(o.back().at, d.at); d.s = s; o.push_back(d); }
    }
    for (size_t i = 0; i < o.size(); ++i) { const float* a = o[i ? i - 1 : 0].at; const float* b = o[std::min(i + 1, o.size() - 1)].at; const float l = std::max(1e-4f, flat(a, b)); o[i].side[0] = -(b[1] - a[1]) / l; o[i].side[1] = (b[0] - a[0]) / l; }
    return o;
}
// handles that make a smooth line; a direction given for an end is kept (a road that goes on from another one, an exit that leaves softly)
void soften(std::vector<Bend>& p, const float* first, const float* last)
{
    const size_t n = p.size(); if (n < 2) return;
    // one stretch from bend to bend is an arc, as when one holds the steering wheel. Where only one end has a direction, the other gets the arc's: it turns by twice the angle to the click, 170 degrees at most
    constexpr float pi = 3.14159265f; float arc = 1.f / 3, end_[2]{}; if (n == 2 && (first || last) && !p[0].straight && !p[1].straight) {
        const float dx = p[1].at[0] - p[0].at[0], dy = p[1].at[1] - p[0].at[1]; const auto angle = [](const float* a, float x, float y) { return std::atan2(a[0] * y - a[1] * x, a[0] * x + a[1] * y); }; const auto turned = [&](const float* a, float by) { const float h = std::atan2(a[1], a[0]) + by; end_[0] = std::cos(h); end_[1] = std::sin(h); };
        float whole; if (first && last) whole = std::fabs(angle(first, last[0], last[1])); else { const float to_ = first ? angle(first, dx, dy) : angle(last, dx, dy), t = std::fabs(to_); whole = std::max(t, std::min(2 * t, 170 * pi / 180)); turned(first ? first : last, std::copysign(whole, to_)); (first ? last : first) = end_; }
        whole = std::min(whole, 170 * pi / 180); if (whole > .02f) arc = 4.f / 3 * std::tan(whole / 4) / (2 * std::sin(whole / 2)); }
    const auto slope_ = [&](size_t i, float l0, float l1) { if (!i || i + 1 >= n) return 0.f; const float a = (p[i].at[2] - p[i - 1].at[2]) / std::max(1.f, l0), b = (p[i + 1].at[2] - p[i].at[2]) / std::max(1.f, l1), most = a * b <= 0 ? 0 : 3 * std::min(std::fabs(a), std::fabs(b)); return std::clamp(std::clamp((p[i + 1].at[2] - p[i - 1].at[2]) / std::max(1.f, l0 + l1), -.2f, .2f), -most, most); }; // how it climbs through a point. Not more than the flatter side allows: else a road along the beach dipped into the sea before it climbed a hill
    for (size_t i = 0; i < n; ++i) {
        float d[3]; const float l0 = i ? flat(p[i].at, p[i - 1].at) : 0, l1 = i + 1 < n ? flat(p[i].at, p[i + 1].at) : 0;
        if (p[i].straight) { const float up = slope_(i, l0, l1); for (int k = 0; k < 2; ++k) { p[i].in[k] = i ? (p[i - 1].at[k] - p[i].at[k]) / 3 : 0; p[i].out[k] = i + 1 < n ? (p[i + 1].at[k] - p[i].at[k]) / 3 : 0; } p[i].in[2] = -up * l0 / 3; p[i].out[2] = up * l1 / 3; continue; }
        if (i == 0 && first) { d[0] = first[0]; d[1] = first[1]; } else if (i + 1 == n && last) { d[0] = last[0]; d[1] = last[1]; }
        else if (i == 0 || i + 1 == n) { // an open end continues the bend of its neighbour, so two points make a straight line and three a circle-like arc
            const size_t a = i ? n - 2 : 0; d[0] = p[a + 1].at[0] - p[a].at[0]; d[1] = p[a + 1].at[1] - p[a].at[1];
            if (n > 2) { const size_t q = i ? n - 2 : 1, r = i ? n - 3 : 2; const float lq = std::max(1.f, flat(p[q].at, p[r].at)), la = std::max(1.f, flat(p[a + 1].at, p[a].at)); const float s = i ? 1.f : -1.f, mx = (p[q].at[0] - p[r].at[0]) * s / lq, my = (p[q].at[1] - p[r].at[1]) * s / lq, ux = d[0] / la, uy = d[1] / la, w = std::min(1.f, lq / la) * .5f; d[0] = ux + (ux - mx) * w; d[1] = uy + (uy - my) * w; }
        }
        else { const float a = 1 / std::max(1.f, l0), b = 1 / std::max(1.f, l1); d[0] = (p[i].at[0] - p[i - 1].at[0]) * a * a + (p[i + 1].at[0] - p[i].at[0]) * b * b; d[1] = (p[i].at[1] - p[i - 1].at[1]) * a * a + (p[i + 1].at[1] - p[i].at[1]) * b * b; }
        const float l = std::max(1e-5f, std::hypot(d[0], d[1])); d[0] /= l; d[1] /= l;
        const float up = slope_(i, l0, l1); // ends lie level: junctions stay flat
        for (int k = 0; k < 2; ++k) { p[i].in[k] = -d[k] * l0 * arc; p[i].out[k] = d[k] * l1 * arc; } p[i].in[2] = -up * l0 / 3; p[i].out[2] = up * l1 / 3;
    }
}
constexpr float kTube = 7, kTallest = 12, kCover = 1; // so high is a tunnel inside, at the least and at the most; so much more land has to lie over the road, over its whole width, before it becomes one
float land_was(float x, float y) // how high the land lay before this step
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b);
    const auto at = [](int p, int q) { const auto f = g_stroke.find(key(p >> 6, q >> 6)); return base_at(p, q) + (f == g_stroke.end() ? change_at(p, q) : f->second[static_cast<size_t>((q & 63) * 64 + (p & 63))]); };
    return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v;
}
float cover(const Look& l, const Dot& d, float (*land)(float, float) = height) { const float half = l.width() / 2 + .5f + l.side(); float m = 9e9f; for (const float s : {-1.f, -.5f, 0.f, .5f, 1.f}) m = std::min(m, land(d.at[0] + d.side[0] * half * s, d.at[1] + d.side[1] * half * s)); return m - d.at[2]; }
float covers(const Look& l, const Dot& d, float (*land)(float, float) = height) { const float half = l.width() / 2 + .5f + l.side(); std::array<float, 5> v{}; for (size_t i = 0; i < 5; ++i) { const float s = static_cast<float>(i) / 2 - 1; v[i] = land(d.at[0] + d.side[0] * half * s, d.at[1] + d.side[1] * half * s); } std::sort(v.begin(), v.end()); return v[2] - d.at[2]; } // so much land lies over most of its width
float hangs(const Look& l, const Dot& d, float (*land)(float, float) = height) { const float half = l.width() / 2 + .8f; float m = 9e9f; for (const float s : {-1.f, 0.f, 1.f}) m = std::min(m, land(d.at[0] + d.side[0] * half * s, d.at[1] + d.side[1] * half * s)); return d.at[2] - m; } // how far the road hangs over the land, at the side where that is most
constexpr float kOneBridge = 60; // a bridge that touches the land for less than this between two of its stretches stays one bridge: walls that end and begin again looked broken, and under the short bits of ground one saw through
float waterline(float x, float y); /* lakes.inl: how high the water stands here, or beside here on its shore. 0: the sea */ float water_top(float x, float y);
constexpr float kOverSea = 2.5f; // in the sea a road lies so high over the water: any lower, and the waves run over it. From the shore it climbs to that until the sea is 1.5 m deep
// where a road touches the land, where it needs a bridge or a tunnel; stretches shorter than 12 m join their neighbour
void find_parts(Way& w, float (*land)(float, float) = height) // land: which one it is measured by
{
    const std::vector<Dot> d = dots(w.p, 4); w.parts.clear(); if (d.size() < 2) { w.parts.push_back({1, 0}); return; }
    struct R { float a, b; int k; }; std::vector<R> r; const float len = std::max(.1f, d.back().s);
    std::vector<int> kinds; for (size_t i = 0; i + 1 < d.size(); ++i) { const float up = d[i].at[2] - land(d[i].at[0], d[i].at[1]); const bool sea = land(d[i].at[0], d[i].at[1]) < waterline(d[i].at[0], d[i].at[1]) + .3f; kinds.push_back(sea && up > .5f ? 1 : w.look.sits != AsBridge && up < -5 && cover(w.look, d[i], land) > w.look.tall + kCover ? 2 : w.look.sits == OnGround ? 0 : (w.look.sits == AsBridge ? hangs(w.look, d[i], land) > .8f : up > 4) ? 1 : 0); }
    if (w.look.sits == AsBridge) for (size_t i = 0; i < kinds.size(); ++i) if (!kinds[i] && hangs(w.look, d[i + 1], land) > .8f) kinds[i] = 1; // it begins where it leaves the land, not a step later: over a cliff the first metres hung in the air
    if (w.look.sits == OnGround || w.look.sits == Through) { const auto off = [&](size_t i) { const float h = land(d[i].at[0], d[i].at[1]); return !kinds[i] && d[i].at[2] - h > 1.2f && h < waterline(d[i].at[0], d[i].at[1]) + kOverSea; }; for (size_t i = 1; i < kinds.size(); ++i) if (kinds[i - 1] == 1 && off(i)) kinds[i] = 1; for (size_t i = kinds.size() - 1; i-- > 0;) if (kinds[i + 1] == 1 && off(i)) kinds[i] = 1; } // a bridge out to sea begins where the road leaves the beach, not first at the water
    for (size_t i = 0; i < kinds.size(); ++i) { if (!r.empty() && r.back().k == kinds[i]) r.back().b = d[i + 1].s; else r.push_back({d[i].s, d[i + 1].s, kinds[i]}); }
    if (w.look.sits == AsBridge) { for (size_t i = 1; i + 1 < r.size(); ++i) if (!r[i].k && r[i - 1].k == 1 && r[i + 1].k == 1 && r[i].b - r[i].a < kOneBridge) r[i].k = 1; std::vector<R> q; for (const R& e : r) { if (!q.empty() && q.back().k == e.k) q.back().b = e.b; else q.push_back(e); } r = q; }
    const auto goes_on = [&](size_t i) { // a short tunnel at a junction inside of the hill: there the tunnels of the other roads go on, and the hill stays closed. Only one so short that the room there would look out of the hill doesn't count
        if (r[i].k != 2 || (i && i + 1 < r.size())) return false; const bool end = i > 0; const Node* const n = node(end ? w.to : w.from); if (!n || n->ring) return false; float half = 0; for (const Way& o : g_roads.ways) if (o.id != w.id && (o.from == n->id || o.to == n->id)) half = std::max(half, o.look.width() / 2 + o.look.side()); return half > 0 && r[i].b - r[i].a + (end ? 2 : -2) > std::max(half, w.look.width() / 2 + w.look.side()) * 1.06f + 1.2f; };
    const auto way_out = [&](size_t i) { // where a road simply ends in the open, a few metres behind the hill: short as they are, the tunnel needs them for its mouth. Else it ran on to the road's last point, and the land closed over that
        if (r[i].k || (i && i + 1 < r.size()) || r[i ? i - 1 : 1].k != 2) return false; const int id = i ? w.to : w.from; const Node* const n = node(id); if (n && pad(*n)) return false; return std::none_of(g_roads.ways.begin(), g_roads.ways.end(), [&](const Way& o) { return o.id != w.id && id > 0 && (o.from == id || o.to == id); }); };
    for (bool more = true; more && r.size() > 1;) { more = false; for (size_t i = 0; i < r.size(); ++i) if (r[i].b - r[i].a < 12 && !goes_on(i) && !way_out(i) && !(w.look.sits == AsBridge && r[i].k == 1 && std::any_of(d.begin(), d.end(), [&](const Dot& e) { return e.s > r[i].a - .1f && e.s < r[i].b + .1f && hangs(w.look, e, land) > 1.5f; })) /* a short bridge stays one: no land comes along to carry it */) { r[i].k = i ? r[i - 1].k : r[i + 1].k; std::vector<R> q; for (const R& e : r) { if (!q.empty() && q.back().k == e.k) q.back().b = e.b; else q.push_back(e); } r = q; more = true; break; } }
    for (size_t i = 0; i < r.size(); ++i) { float mouth = i + 1 < r.size() && (r[i].k == 2) != (r[i + 1].k == 2) ? 2.f : 0; if ((w.look.sits == OnGround || w.look.sits == Through) && i + 1 < r.size() && !r[i].k && r[i + 1].k == 1) for (size_t j = 1; j < d.size(); ++j) if (d[j].s >= r[i].b - .01f) { mouth = d[j].s - d[j - 1].s; break; } w.parts.push_back({(r[i].b - mouth) / len, r[i].k}); } w.parts.back().until = 1; // a mouth lies between two of the places that were looked at: the land before it is dug away, and yet the next look finds it where it was. The same at the beach: the ground ends at the last place where the road still touched it
}
bool rises(int node_, int way_) { for (const Way& w : g_roads.ways) if (w.look.sits == AsBridge && (way_ ? w.id == way_ : w.from == node_ || w.to == node_)) return true; return false; } // may this road, or this end of roads, be raised? Only a bridge
int kind_at(const Way& w, float share) { for (const Stretch& s : w.parts) if (share <= s.until) return s.kind; return 0; }
float steepest(const std::vector<Bend>& p) { float m = 0; const std::vector<Dot> d = dots(p, 8); for (size_t i = 1; i < d.size(); ++i) m = std::max(m, std::fabs(d[i].at[2] - d[i - 1].at[2]) / std::max(.5f, d[i].s - d[i - 1].s)); return m; }

// ---- finding what the mouse is near ----
struct Near { int node = 0, way = 0, point = -1; float share = 0, at[3]{}, d = 9e9f; int seg = 0; float t = 0; int old = -1; int span = 0; /* the end of the way over an old stone bridge: 1 + which thing it is */ bool any() const { return node || way || old >= 0 || span; } };
int g_only = 0; // which roads are looked at: 0 all of them, 1 those for cars, 2 the sidewalks of their own. They pass each other by: a sidewalk ends beside a road and goes on behind it
bool of_it(const Way& w) { return !g_only || (g_only == 3 ? w.look.walked() && !w.look.foot : (g_only == 2) == w.look.foot); } // 1 roads, 2 sidewalks of their own, 3 of the roads only the paths
bool of_it(const Node& n) { if (g_only) for (const Way& w : g_roads.ways) if (w.from == n.id || w.to == n.id) return of_it(w); return g_only != 2; } // all that meets at one point is of one kind
struct Only { int was; explicit Only(int i) : was(g_only) { g_only = i; } explicit Only(const Look& k) : Only(k.foot ? 2 : 1) {} ~Only() { g_only = was; } Only(const Only&) = delete; Only& operator=(const Only&) = delete; };
const char* const kFootStyle = "Sidewalk";
Near near_road(float x, float y, float reach, int without = 0, bool ends = true) // without: a point that is being dragged, and its roads; ends: may it be the end of a road
{
    Near b; const float q[2] = {x, y};
    for (const Node& n : g_roads.nodes) { if (n.id == without || !ends) continue; const float d = n.ring ? std::max(0.f, std::fabs(flat(n.at, q) - n.radius) - static_cast<float>(n.lanes) * 2) : std::max(0.f, flat(n.at, q) - n.turn); /* from the edge of a roundabout's lane, as from the edge of a road */ if (d < reach && d < b.d && of_it(n)) { b = {}; b.node = n.id; b.d = d; std::memcpy(b.at, n.at, 12); } }
    if (b.node) return b; // ends and junctions come first
    for (const Way& w : g_roads.ways) {
        if (!of_it(w) || (without && (w.from == without || w.to == without))) continue; bool close = false; for (size_t i = 0; i + 1 < w.p.size() && !close; ++i) { const float r = flat(w.p[i].at, w.p[i + 1].at) + reach + 20; close = flat(w.p[i].at, q) < r; } if (!close) continue;
        const std::vector<Dot> d = dots(w.p, 3); for (const Dot& e : d) { const float l = flat(e.at, q); if (l < reach + w.look.width() / 2 && l < b.d) { b = {}; b.way = w.id; b.d = l; b.share = e.s / std::max(.1f, d.back().s); b.seg = e.seg; b.t = e.t; std::memcpy(b.at, e.at, 12); } }
    }
    if (b.way) { const Way& w = *way(b.way); for (size_t i = 1; i + 1 < w.p.size(); ++i) if (flat(w.p[i].at, q) < reach) b.point = static_cast<int>(i); }
    return b;
}
int add_node(const float* at_) { Node n; n.id = g_roads.next++; std::memcpy(n.at, at_, 12); g_roads.nodes.push_back(n); return n.id; }
int split(int id, int seg, float t) // a junction in the middle of a road: the road becomes two, the line stays the same
{
    Way* w = way(id); if (!w) return 0;
    const float l_ = std::max(1.f, flat(w->p[static_cast<size_t>(seg)].at, w->p[static_cast<size_t>(seg) + 1].at)); const bool at0 = t * l_ < 2, at1 = !at0 && (1 - t) * l_ < 2;
    if (seg == 0 && at0) return w->from; if (seg + 2 == static_cast<int>(w->p.size()) && at1) return w->to;
    if (at0 || at1) { // on a bend that is there already
        const size_t k = static_cast<size_t>(t > .5f ? seg + 1 : seg); const int n = add_node(w->p[k].at); w = way(id); Way z = *w; z.id = g_roads.next++; z.from = n; z.p.assign(w->p.begin() + static_cast<std::ptrdiff_t>(k), w->p.end()); w->p.resize(k + 1); w->to = n;
        for (int i = 0; i < 3; ++i) z.p.front().in[i] = w->p.back().out[i] = 0; z.p.front().cut = w->p.back().cut = -z.id; find_parts(*w); find_parts(z); g_roads.ways.push_back(std::move(z)); return n;
    }
    const Bend a = w->p[static_cast<size_t>(seg)], b = w->p[static_cast<size_t>(seg) + 1]; Bend m, a2 = a, b2 = b;
    for (int i = 0; i < 3; ++i) { const float p0 = a.at[i], p1 = p0 + a.out[i], p3 = b.at[i], p2 = p3 + b.in[i], q0 = p0 + (p1 - p0) * t, q1 = p1 + (p2 - p1) * t, q2 = p2 + (p3 - p2) * t, r0 = q0 + (q1 - q0) * t, r1 = q1 + (q2 - q1) * t, c = r0 + (r1 - r0) * t; m.at[i] = c; m.in[i] = r0 - c; m.out[i] = r1 - c; a2.out[i] = q0 - p0; b2.in[i] = q2 - p3; }
    m.straight = a.straight && b.straight; m.dam = a.dam + (b.dam - a.dam) * t * t * (3 - 2 * t); /* as far raised as the road is there */ const int n = add_node(m.at); w = way(id); Way z = *w; z.id = g_roads.next++; z.from = n; z.p.assign(w->p.begin() + seg + 1, w->p.end()); z.p[0] = b2; m.cut = z.id; z.p.insert(z.p.begin(), m); z.p[0].in[0] = z.p[0].in[1] = z.p[0].in[2] = 0;
    w->p.resize(static_cast<size_t>(seg) + 1); w->p.back() = a2; w->p.push_back(m); w->p.back().out[0] = w->p.back().out[1] = w->p.back().out[2] = 0; w->to = n; find_parts(*w); find_parts(z); g_roads.ways.push_back(std::move(z)); return n;
}
constexpr float kSharp = -.75f; // 139 degrees
// the direction a new road should start with at a node: straight on from a single road, softly out of one it leaves at a small angle; false = free
bool way_off(const float* at_, float* o); // things.inl: does the way over an old stone bridge end here, and which way does a road leave it?
bool walked_node(int id) { bool any = false; for (const Way& w : g_roads.ways) if (w.from == id || w.to == id) { if (!w.look.walked()) return false; any = true; } return any; } // only paths or sidewalks end here
bool held_end(const Node& n) { return n.old >= 0 || (way_off(n.at, nullptr) && walked_node(n.id)); } // its height is not the road's own: it lies on one of the island's roads, or on a bridge of stone
bool start_way(int id, const float* toward, float* o, int without = 0, float least = .2f) // least: how sharp a turn off the end of a single road may be, the cosine
{
    const Node* n = node(id); if (!n || n->ring) return false; float best = std::cos(38 * 3.14159265f / 180); bool found = false; float d[2] = {toward[0] - n->at[0], toward[1] - n->at[1]}; const float l = std::max(1e-3f, std::hypot(d[0], d[1])); d[0] /= l; d[1] /= l; int count = 0; float only[2]{};
    for (const Way& w : g_roads.ways) for (int e = 0; e < 2; ++e) {
        if (w.id == without || (e ? w.to : w.from) != id) continue; const Bend& b = e ? w.p.back() : w.p.front(); const float* h = e ? b.in : b.out; const float m = std::max(1e-4f, std::hypot(h[0], h[1])); const float out[2] = {h[0] / m, h[1] / m}; ++count; only[0] = -out[0]; only[1] = -out[1];
        for (const float s : {1.f, -1.f}) { const float c = (d[0] * out[0] + d[1] * out[1]) * s; if (c > best) { best = c; o[0] = out[0] * s; o[1] = out[1] * s; found = true; } } }
    if (count == 1 && d[0] * only[0] + d[1] * only[1] > least) { o[0] = only[0]; o[1] = only[1]; return true; }
    if (!count) { float q[2]; if (way_off(n->at, q) && d[0] * q[0] + d[1] * q[1] > least) { o[0] = q[0]; o[1] = q[1]; return true; } } // straight on from the bridge it begins at
    if (count == 1 && least < 0) return false; // a bend never runs back along the road it comes from
    return found;
}
void onto_ring(const Node& n, const float* from, float* at_) { const float l = std::max(1e-3f, flat(from, n.at)); at_[0] = n.at[0] + (from[0] - n.at[0]) / l * n.radius; at_[1] = n.at[1] + (from[1] - n.at[1]) / l * n.radius; at_[2] = n.at[2]; }
float rest_at(const float* a) { const float h = height(a[0], a[1]), top = waterline(a[0], a[1]); return std::max(top, h) + .2f + (kOverSea - .2f) * std::clamp((top - h) / 1.5f, 0.f, 1.f); } // how high a road lies there when nobody says otherwise
float over_rest(const float* a) { const float up = a[2] - rest_at(a); return height(a[0], a[1]) < waterline(a[0], a[1]) ? std::max(0.f, up) : up; } // how far somebody has raised it from there, or sunk it into the land. What lies in the waves (from before 1.14.0) comes out of them once it is pulled
// a road laid over hills goes up and down with them: where it would be more than 2 m off the land, it gets a point more there. Not for stretches that were meant to be high or deep
void follow_land(std::vector<Bend>& p, const float* first, const float* last, bool only_sea = false) // only_sea: it was laid before, and just has to stay out of the waves
{
    const auto off = [](const float* a) { return a[2] - rest_at(a); }; const auto wet = [](const float* a) { return height(a[0], a[1]) < waterline(a[0], a[1]); };
    const auto deep = [](const float* a) { const float h = height(a[0], a[1]), top = waterline(a[0], a[1]); return top > 0 ? h < top - .3f && a[2] > h - 5 : h < -1.5f; }; // a lake lies on its land: far below its floor a tunnel goes on
    { bool up = false; for (size_t i = 1; i + 1 < p.size(); ++i) if (deep(p[i].at) && off(p[i].at) < -.5f) p[i].at[2] = rest_at(p[i].at), up = true; if (up) soften(p, first, last); }
    for (int round = 0; round < 24; ++round) {
        float worst = 2; int seg = -1; float t = 0;
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            const float len = flat(p[i].at, p[i + 1].at); if (len < 36) continue; { const int n = static_cast<int>(len / 6) + 1; for (int k = 1; k < n; ++k) { const float u = static_cast<float>(k) / static_cast<float>(n); if (std::min(u, 1 - u) * len < 17) continue; float a[3]; curve(p[i], p[i + 1], u, a); if (!deep(a)) continue; if (const float m = 1.6f - off(a); m > worst) { worst = m; seg = static_cast<int>(i); t = u; } } } // from beach to beach, across a bay
            if (only_sea || std::fabs(off(p[i].at)) > 1.2f || std::fabs(off(p[i + 1].at)) > 1.2f || len < 50) continue; const bool to_sea = wet(p[i].at) || wet(p[i + 1].at);
            const int n = static_cast<int>(len / 6) + 1; for (int k = 1; k < n; ++k) { const float u = static_cast<float>(k) / static_cast<float>(n); if (u * len < 22 || (1 - u) * len < 22) continue; float a[3]; curve(p[i], p[i + 1], u, a); const float h = height(a[0], a[1]), top = waterline(a[0], a[1]); if (h < top + .3f) continue; const float m = std::fabs(off(a)) - (to_sea && h < top + kOverSea && a[2] > h ? 1.5f : 0); /* on its way to the sea it doesn't dip down to the beach first */ if (m > worst) { worst = m; seg = static_cast<int>(i); t = u; } } // over water it stays level: a bridge
        }
        if (seg < 0) return; Bend b; curve(p[static_cast<size_t>(seg)], p[static_cast<size_t>(seg) + 1], t, b.at); b.at[2] = rest_at(b.at); b.dam = p[static_cast<size_t>(seg)].dam + (p[static_cast<size_t>(seg) + 1].dam - p[static_cast<size_t>(seg)].dam) * t; b.made = b.dam != 0; b.straight = p[static_cast<size_t>(seg)].straight && p[static_cast<size_t>(seg) + 1].straight; p.insert(p.begin() + seg + 1, b); soften(p, first, last);
    }
}
float floor_at(const float* a) { return rest_at(a); } // as low as a road may lie: on the land, and over the sea out of the waves
float deck_floor(const Bend& a, const Bend& b, float t, const float* at_, float half) // the same for a whole deck: on a slope the land at its upper side counts
{
    float u[3], v[3]; curve(a, b, std::max(0.f, t - .02f), u); curve(a, b, std::min(1.f, t + .02f), v); const float l = std::max(1e-4f, flat(u, v)), x = -(v[1] - u[1]) / l * half, y = (v[0] - u[0]) / l * half; float z = floor_at(at_); for (const float s : {-1.f, -.5f, .5f, 1.f}) { const float q[2] = {at_[0] + x * s, at_[1] + y * s}; z = std::max(z, floor_at(q)); } return z;
}
// a bridge never goes under the land: where a hill is in its way, it gets a point on top of it
void over_land(std::vector<Bend>& p, const float* first, const float* last, float half)
{
    bool up = false; for (size_t i = 1; i + 1 < p.size(); ++i) if (const float z = deck_floor(p[i], p[i + 1], 0, p[i].at, half); p[i].at[2] < z - .01f) { p[i].at[2] = z; up = true; } if (up) soften(p, first, last);
    for (int round = 0; round < 40; ++round) {
        float worst = .3f; int seg = -1; float t = 0;
        for (size_t i = 0; i + 1 < p.size(); ++i) { const float len = flat(p[i].at, p[i + 1].at); if (len < 12) continue; const int n = static_cast<int>(len / 3) + 1; for (int k = 1; k < n; ++k) { const float u = static_cast<float>(k) / static_cast<float>(n); if (u * len < 5 || (1 - u) * len < 5) continue; float a[3]; curve(p[i], p[i + 1], u, a); if (const float m = deck_floor(p[i], p[i + 1], u, a, half) - a[2]; m > worst) { worst = m; seg = static_cast<int>(i); t = u; } } }
        if (seg < 0) return; const size_t at_ = static_cast<size_t>(seg); Bend b; curve(p[at_], p[at_ + 1], t, b.at); b.at[2] = deck_floor(p[at_], p[at_ + 1], t, b.at, half); b.straight = p[at_].straight && p[at_ + 1].straight; p.insert(p.begin() + seg + 1, b); soften(p, first, last);
    }
}
bool in_waves(const Way& w) // in the sea, or in the water of a lake (a tunnel below its floor may stay)
{
    const std::vector<Dot> l = dots(w.p, 4); if (l.empty()) return false; const float len = std::max(.1f, l.back().s); for (const Dot& d : l) { const float h = height(d.at[0], d.at[1]), top = waterline(d.at[0], d.at[1]); if (top > 0 ? h < top - .3f && d.at[2] < top + .1f && kind_at(w, d.s / len) != 2 : h < -1.5f && d.at[2] < kOverSea - .5f) return true; } return false;
}
bool under_land(const Way& w) { const float half = w.look.width() / 2; for (const Dot& d : dots(w.p, 4)) for (const float s : {-1.f, 0.f, 1.f}) { const float q[2] = {d.at[0] + d.side[0] * half * s, d.at[1] + d.side[1] * half * s}; if (d.at[2] < floor_at(q) - .7f) return true; } return false; }
// ---- straight through: a road that goes as evenly as can be from one end to the other, whatever the land does ----
namespace rise { bool on_ground(int id); size_t cut_at(std::vector<Bend>& p, size_t k, float t); float take_out(std::vector<Bend>& p, size_t i); void start(const std::vector<int>& ids); std::vector<std::vector<int>> parted(const std::vector<int>& ids); float move(const std::vector<int>& ids, float by, bool stop, int* why); void carry_land(Roads& was, const std::vector<int>& ids); } // rise.inl
std::vector<float> far_along(const std::vector<Bend>& p) { std::vector<float> o(p.size(), 0.f); for (const Dot& d : dots(p, 4)) if (d.t > 0) o[static_cast<size_t>(d.seg) + 1] = d.s; return o; } // how far along the road each of its points is
void fewer(std::vector<Bend>& p) // the points that only followed the land go: without them the road runs the same way on the map
{
    for (size_t i = p.size() - 1; p.size() > 2 && i-- > 1;) { std::vector<Bend> q = p; rise::take_out(q, i); float most = 0; for (int k = 1; k < 16; ++k) { float a[3], best = 9e9f; curve(p[k < 8 ? i - 1 : i], p[k < 8 ? i : i + 1], static_cast<float>(k % 8 + (k == 8)) / 8, a); for (int e = 0; e <= 40; ++e) { float b[3]; curve(q[i - 1], q[i], static_cast<float>(e) / 40, b); best = std::min(best, flat(a, b)); } most = std::max(most, best); } if (most < 1.5f) p = std::move(q); }
}
void point_near(std::vector<Bend>& p, float s, float room) // a point so far along the road, if there is none close by
{
    const std::vector<float> at_ = far_along(p); for (const float v : at_) if (std::fabs(v - s) < room) return; for (const Dot& d : dots(p, 2)) if (d.s >= s) { const size_t k = rise::cut_at(p, static_cast<size_t>(d.seg), std::clamp(d.t, .02f, .98f)); p[k].made = false; return; }
}
void even_out(std::vector<Bend>& p, const float* first, const float* last, float deep = 0) // soft at both ends, so a junction stays flat. deep: so much lower between them, with a ramp at each end
{
    if (p.size() < 2) return; soften(p, first, last); const float len = std::max(1.f, far_along(p).back()), z0 = p.front().at[2], z1 = p.back().at[2], c = len > 90 ? std::clamp(len * .12f, 15.f, 60.f) : 0, up = (z1 - z0) / std::max(1.f, len - c), ramp = std::min(len * .42f, std::max(12.f, deep / .12f));
    const auto high_ = [&](float s) { const float a = std::min(s, len - s); float z = c <= 0 ? z0 + (z1 - z0) * s / len : s < c ? z0 + up * s * s / (2 * c) : s > len - c ? z1 - up * (len - s) * (len - s) / (2 * c) : z0 + up * (s - c / 2); if (deep > 0) z -= deep * std::min(1.f, a / ramp); return z; };
    if (c > 0 && std::fabs(z1 - z0) > 1) for (const float s : {len - c, c}) point_near(p, s, 10); if (deep > .1f) for (const float s : {len - ramp, ramp}) point_near(p, s, 6);
    const std::vector<float> at_ = far_along(p); for (size_t i = 1; i + 1 < p.size(); ++i) p[i].at[2] = high_(at_[i]), p[i].dam = p[i].ramp = 0, p[i].made = false; soften(p, first, last);
}
void settle(Way& w, bool fresh = false, bool over = false) // after its ends have moved: ends on their nodes, handles smooth again
{
    const Node *a = node(w.from), *b = node(w.to); if (!a || !b || w.p.size() < 2) return;
    // bends that lie inside of a roundabout go: the road would run back into its middle
    if (a->ring) while (w.p.size() > 2 && flat(w.p[1].at, a->at) < a->radius + 6) w.p.erase(w.p.begin() + 1);
    if (b->ring) while (w.p.size() > 2 && flat(w.p[w.p.size() - 2].at, b->at) < b->radius + 6) w.p.erase(w.p.end() - 2);
    const float za = w.p.front().at[2], zb = w.p.back().at[2]; if (a->ring) onto_ring(*a, w.p[1].at, w.p.front().at); else std::memcpy(w.p.front().at, a->at, 12);
    if (b->ring) onto_ring(*b, w.p[w.p.size() - 2].at, w.p.back().at); else std::memcpy(w.p.back().at, b->at, 12);
    const auto way_at = [&](int id, const Bend& e, const float* own, const float* toward, float* o) { // a bend that was drawn on from the end of a road keeps on doing so, however sharp it turns
        if (!e.straight && start_way(id, toward, o, w.id, kSharp)) { const float m = std::max(1e-4f, std::hypot(own[0], own[1])); if (fresh || (own[0] * o[0] + own[1] * o[1]) / m > .94f) return true; } return start_way(id, toward, o, w.id); };
    float f[2], l[2]; const bool hf = way_at(w.from, w.p.front(), w.p.front().out, w.p[1].at, f), hl = way_at(w.to, w.p.back(), w.p.back().in, w.p[w.p.size() - 2].at, l); if (hl) { l[0] = -l[0]; l[1] = -l[1]; } soften(w.p, hf ? f : nullptr, hl ? l : nullptr); if (w.look.sits == Through) { const float da = w.p.front().at[2] - za, db = w.p.back().at[2] - zb; if (fresh) even_out(w.p, hf ? f : nullptr, hl ? l : nullptr); else if (std::fabs(da) + std::fabs(db) > .01f) { const std::vector<float> s_ = far_along(w.p); for (size_t i = 1; i + 1 < w.p.size(); ++i) w.p[i].at[2] += da + (db - da) * s_[i] / std::max(1.f, s_.back()); soften(w.p, hf ? f : nullptr, hl ? l : nullptr); } /* an end went up or down: the whole line goes along */ follow_land(w.p, hf ? f : nullptr, hl ? l : nullptr, true); } else if (fresh || (over && w.look.sits == OnGround)) follow_land(w.p, hf ? f : nullptr, hl ? l : nullptr, !fresh); if ((fresh || over) && w.look.sits == AsBridge) over_land(w.p, hf ? f : nullptr, hl ? l : nullptr, w.look.width() / 2); find_parts(w);
}
// what lies wholly inside of a new roundabout (or is only a stump beside it) goes away
void clear_ring(int id)
{
    const Node* const r = node(id); if (!r || !r->ring) return; const float c[2] = {r->at[0], r->at[1]}, far_ = r->radius + 6;
    std::erase_if(g_roads.ways, [&](const Way& w) { if ((w.from == id) == (w.to == id)) return false; const Node* const o = node(w.from == id ? w.to : w.from); return o && !o->ring && flat(o->at, c) < far_ && std::all_of(w.p.begin(), w.p.end(), [&](const Bend& b) { return flat(b.at, c) < far_; }); });
}
void tidy() // nodes nobody uses go away; a roundabout stays
{
    std::erase_if(g_roads.nodes, [](const Node& n) { return !n.ring && std::none_of(g_roads.ways.begin(), g_roads.ways.end(), [&](const Way& w) { return w.from == n.id || w.to == n.id; }); });
}

// ---- the land fits itself to a road ----
struct Bed { float x, y, z, half, more = 0; float up[2]{}; uint64_t round = ~0ull; }; /* round: of a roundabout, beside which of 64 parts round it the sidewalk lies */ // more: a wider bank here, for a road that lies high over the land or deep in it. up: how far from the middle the paving ends where a sidewalk lies beside it, on the right and on the left (0: none)
constexpr float kHalfTurn = 3.1415927f; int round_part(float x, float y) { return std::clamp(static_cast<int>((std::atan2(y, x) + kHalfTurn) * 32 / kHalfTurn), 0, 63); } float verge(const Bed& b, bool left, float away, float x, float y) { const float e = b.up[left]; return e <= 0 || away < e + .55f || (b.round != ~0ull && !(b.round >> round_part(x - b.x, y - b.y) & 1)) ? 0.f : .12f + .08f * std::min(1.f, (away - e - .55f) / 1.05f); } // so much higher than under the road the land is beside a sidewalk: a step of a few centimetres, not a wall. The ground in the game has a point every 2 m: any nearer or steeper, and the grass came through the edge of the road
constexpr float kFootUp = .18f; Bed ring_bed(const Node& n); // the same under one of its own: there is no road to keep free
constexpr float kRimWide = 1.2f; // so far out reaches the strip beside a road, with its steep end
void rounded(const Way& w, std::vector<Dot>& d); float bend_at(const Way& w, bool end); float mouth_at(const Way& w, bool end); void corner_spots(const Node& n, std::vector<std::array<float, 3>>& o); void closer(const Way& w, const float* bent, std::vector<Dot>& d); size_t corners_fit(); // meets.inl: roads bend where two of them meet, and run into each other at a crossing
uint64_t g_meet_round = 0; struct KeepMeets { uint64_t was = g_meet_round; KeepMeets() { static uint64_t n = 0; if (!was) g_meet_round = ++n; } ~KeepMeets() { g_meet_round = was; } KeepMeets(const KeepMeets&) = delete; KeepMeets& operator=(const KeepMeets&) = delete; }; // while none of the roads changes, each point is looked at just once
float road_cut(const Way& w, bool end); float ring_half(const Node& n) { return static_cast<float>(n.lanes) * 2; } // half as wide as the lane that goes round
struct Level { float cut[2]{}, z[2]{}; bool there = false; std::vector<std::array<float, 2>> along[2]; float run[2]{16, 16}; std::vector<std::array<float, 2>> lift; /* a sidewalk of its own: where roads go through it, and so much higher they are there */ }; void foot_lift(const Way& w, Level& l); float lift_at(const std::vector<std::array<float, 2>>& l, float s, float len); /* walks.inl */ void beside(const Way& w, bool end, Level& l); float high_on(const std::vector<std::array<float, 2>>& t, float s); void finer(const Level& l, float len, std::vector<Dot>& d); /* along: it runs beside another one there and is as high as that; so far from the point, how high: meets.inl. run: so long it takes to come to its own height */ // at a junction all roads lie at one height, and run softly on to their own from there
Level level_of(const Way& w) { Level l; for (int e = 0; e < 2; ++e) { const Node* const n = node(e ? w.to : w.from); const float c = road_cut(w, e == 1); if (!n || n->ring || c <= 0) continue; l.cut[e] = c; l.z[e] = n->at[2]; l.there = true; beside(w, e == 1, l); } if (w.look.foot) foot_lift(w, l); return l; }
float level_z(const Level& l, float s, float len, float z) { if (l.there) for (int e = 0; e < 2; ++e) if (l.cut[e] > 0) { const float away = e ? len - s : s, k = away <= l.cut[e] ? 1.f : 1 - ease((away - l.cut[e]) / l.run[e]); z += ((l.along[e].empty() ? l.z[e] : high_on(l.along[e], away)) - z) * k; } return l.lift.empty() ? z : z + lift_at(l.lift, s, len); }
struct Run { std::vector<Bed> b; std::vector<Gate> mouths; int beach = 0; float bank = 12; bool cut = false, corner = false; size_t first = 0, last = SIZE_MAX; }; // first, last: only the land along these of its places is changed. corner: of a crossing, see corner_beds. one piece of a road's bed, from one bridge or tunnel to the next. cut: the deck of a bridge, there land is only taken away
std::vector<Run> runs_of(const Way& w, bool banks); std::vector<std::array<float, 2>> foot_gaps(const Way& w); /* walks.inl */ void corner_beds(const Way& w, bool banks, std::vector<Run>& all); // the land under the corners of a crossing: meets.inl
std::vector<int> g_in_hand; struct InHand { std::vector<int> was; explicit InHand(const std::vector<int>& ids) : was(ids) { g_in_hand.swap(was); } ~InHand() { g_in_hand.swap(was); } InHand(const InHand&) = delete; InHand& operator=(const InHand&) = delete; }; // the roads somebody has in hand just now: these shape the land with all of their length
Roads* roads_before(); // editor.inl: as they were before this step; none when nothing has been changed in it yet
constexpr float kLevel = 4; // roads that pass each other higher than this do not meet: a bridge
constexpr float kHidden = 2.5f; // so much land over a road is a hill that was built over it later
bool has_tunnel(const Way& w) { return w.look.sits != AsBridge && std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; }); }
struct Lay { float x, y, z; };
std::vector<Lay> lay_before(const Way& w) // where this road ran before the step, and how high it really lay: near a junction it has the junction's height, and that may be another one now
{
    std::vector<Lay> o; Roads* const was = roads_before(); if (!was) return o; const bool known = std::any_of(was->ways.begin(), was->ways.end(), [&](const Way& q) { return q.id == w.id; }); std::vector<int> mine; // a road that was cut in two in this step has a new number, and one that two melted into has only one of theirs: then the ones that are gone or shorter now count
    for (const Way& q : was->ways) if (const Way* const now = way(q.id); q.id == w.id || !now || (!known && (now->from != q.from || now->to != q.to || now->p.size() != q.p.size()))) mine.push_back(q.id);
    if (mine.empty()) return o; std::swap(g_roads, *was); const uint64_t round_ = std::exchange(g_meet_round, 0); for (const int id : mine) { const Way& q = *way(id); std::vector<Dot> d = dots(q.p, 4); if (d.empty()) continue; rounded(q, d); const float len = std::max(.1f, d.back().s); const Level lv = level_of(q); for (const Dot& e : d) o.push_back({e.at[0], e.at[1], level_z(lv, e.s, len, e.at[2])}); } std::swap(g_roads, *was); g_meet_round = round_; return o;
}
std::unordered_map<int, std::vector<Run>> g_runs; int g_runs_kept = 0; struct KeepRuns { KeepRuns() { ++g_runs_kept; } ~KeepRuns() { if (!--g_runs_kept) g_runs.clear(); } KeepRuns(const KeepRuns&) = delete; KeepRuns& operator=(const KeepRuns&) = delete; }; // while roads are fitted one after the other none of them changes: each one's pieces are worked out just once
float core_of(const Way& w) { return w.look.width() / 2 + 1.1f + walk_out(w.look); } // the road itself, from its middle; what its bed is wider is the strip beside it. The land has a point every metre: with less than this one of a higher road beside it came through the road's edge
struct Beside { Bed a, b; int of; float core; int flat; bool cut; bool next = false; float x0 = 0, y0 = 0, x1 = 0, y1 = 0; }; // next: of a road this one meets, or another piece of its own. x0 .. y1: so far it reaches at all. a stretch of another road's bed, which piece it belongs to, how wide that road itself is, and at which end (1 a, 2 b) it stops short
std::vector<int> g_not_yet; // these roads come later: a bank takes no notice of them, unless they meet its road (dug.inl)
std::vector<Beside> other_beds(int way_, int ring, float x0, float y0, float x1, float y1, int piece = -1) // the beds of all other roads and roundabouts that reach into this square, and of this road's own other pieces, one after the other: just as these roads fit the land themselves. While the two differed a little, the strip between two roads jumped to and fro with every touch
{
    std::vector<Beside> o; int of = 0; bool next_ = false; const Way* const me_ = way(way_); const auto shared_ = [&](int id) { const Node* const n = id == me_->from || id == me_->to ? node(id) : nullptr; return n && !n->ring; }; const auto add = [&](const Bed& a, const Bed& b, int of_, float core, int flat_, bool cut) { const float r = std::max(a.half, b.half) + 6, w = std::min(a.x, b.x) - r, s = std::min(a.y, b.y) - r, e = std::max(a.x, b.x) + r, n = std::max(a.y, b.y) + r; if (e > x0 && w < x1 && n > y0 && s < y1) o.push_back({a, b, of_, core, flat_, cut, next_, w, s, e, n}); };
    for (const Node& n : g_roads.nodes) if (pad(n) && n.id != ring && height(n.at[0], n.at[1]) < n.at[2] + kHidden) { const Bed b = ring_bed(n); add(b, b, ++of, b.half - 2, 0, false); }
    for (const Way& w : g_roads.ways) if (w.id != way_ || piece >= 0) {
        next_ = me_ && (w.id == way_ || shared_(w.from) || shared_(w.to)); if (me_ && !next_ && !g_not_yet.empty() && std::find(g_not_yet.begin(), g_not_yet.end(), w.id) != g_not_yet.end()) continue; bool close = false; for (size_t i = 0; i + 1 < w.p.size() && !close; ++i) { const float r = flat(w.p[i].at, w.p[i + 1].at) * 1.5f + w.look.width() + 30; const float* const a = w.p[i].at; close = a[0] + r > x0 && a[0] - r < x1 && a[1] + r > y0 && a[1] - r < y1; } if (!close) continue;
        std::vector<Run> own; const std::vector<Run>* runs = &own; if (!g_runs_kept) own = runs_of(w, false); else { const auto [at, fresh] = g_runs.try_emplace(w.id); if (fresh) at->second = runs_of(w, false); runs = &at->second; }
        int nth = 0; for (const Run& r : *runs) { if (nth++ == piece && w.id == way_) continue; ++of; const size_t n = r.b.size(); const auto shut = [&](const Bed& b, int end) { if (r.beach & end) return end; for (const Gate& g : r.mouths) if (std::hypot(g.x - b.x, g.y - b.y) < .1f) return end; return 0; }; for (size_t i = 0; i + 1 < std::max<size_t>(n, 2); ++i) { const Bed &a = r.b[i], &b = r.b[std::min(i + 1, n - 1)]; add(a, b, of, std::min(core_of(w), a.half), (i ? 0 : shut(a, 1)) | (i + 2 < n ? 0 : shut(b, 2)), r.cut); } }
    }
    return o;
}
std::vector<char> under_hills(const Way& w, const std::vector<Dot>& d, const Level& lv, float len) // over which of these places does a hill lie, that lay there before this step too? What lies hidden leaves the land alone until somebody touches the road itself: else a road beside it dug the whole hill away
{
    const bool tube_ = has_tunnel(w); const float least = tube_ ? w.look.tall + kCover + 1.5f : kHidden; const auto over = tube_ ? cover : covers; // before the mouth of a tunnel the road lies in a cut, up to that deep: this is no hill that came later. A tunnel begins where there is enough land over all of its width
    std::vector<char> h(d.size(), 0), o; std::optional<std::vector<Lay>> was;
    for (size_t i = 0; i < d.size(); ++i) {
        if (w.look.sits != AsBridge && kind_at(w, d[i].s / len) == 2) continue; // in a tunnel nothing is: its mouths have to stay free
        Dot m = d[i]; m.at[2] = level_z(lv, m.s, len, m.at[2]); if (over(w.look, m, height) < least) continue; if (!roads_before()) { h[i] = 1; continue; } if (!was) was = lay_before(w);
        float near_ = 6; bool open_ = true; /* it wasn't here before: then it was laid into the hill just now */ for (size_t k = 0; k < was->size(); ++k) { const Lay &q = (*was)[k], &n = (*was)[std::min(k + 1, was->size() - 1)]; const float dx = n.x - q.x, dy = n.y - q.y, c = dx * dx + dy * dy, t = c > .01f && c < 36 ? std::clamp(((m.at[0] - q.x) * dx + (m.at[1] - q.y) * dy) / c, 0.f, 1.f) : 0; /* between two of them, too: on a very steep road the nearest one lay metres higher or lower */ if (const float l = std::hypot(q.x + dx * t - m.at[0], q.y + dy * t - m.at[1]); l < near_) { near_ = l; m.at[2] = q.z + (n.z - q.z) * t; open_ = over(w.look, m, land_was) < least; } } h[i] = !open_;
    }
    o = h; for (size_t i = 1; i < d.size(); ++i) if (d[i].s - d[i - 1].s < 4) { if (h[i]) o[i - 1] = 1; if (h[i - 1]) o[i] = 1; } return o; // the ones less than 4 m beside a hidden one count too: the end of a cut reaches there, and each touch would uncover one more
}
struct Low { float core = 9e9f, rim = 9e9f, deck = 9e9f, out = 9e9f, next = 9e9f; float bed() const { return core < 9e8f ? core : rim; } }; // how low the land has to be here for the other roads (9e9: none lies here): for a road itself, for the strip beside one, for a bridge. out: how far it is to the nearest bed, next: to the nearest one of a road that is met
Low other_low(const std::vector<Beside>& all, float x, float y) // of each road the place counts that is nearest: the lowest one round about was farther down the slope, and dug a groove under a wide road
{
    Low o; float near_ = 9e9f, d = 9e9f, z = 0, rim = 0; int of = 0; bool cut = false, next = false; const auto done = [&] { if (near_ > 8e9f) return; if (cut) { if (d <= 0) o.deck = std::min(o.deck, z); } else { if (d <= -rim) o.core = std::min(o.core, z); else if (d <= 0) o.rim = std::min(o.rim, z); float& far_ = next ? o.next : o.out; far_ = std::min(far_, d); } near_ = 9e9f; };
    for (const Beside& e : all) {
        if (e.of != of) { done(); of = e.of; } if (e.x1 < x || e.x0 > x || e.y1 < y || e.y0 > y) continue; const Bed &p = e.a, &q = e.b;
        const float dx = q.x - p.x, dy = q.y - p.y, l = std::sqrt(dx * dx + dy * dy), t_ = l > .01f ? ((x - p.x) * dx + (y - p.y) * dy) / (l * l) : 0, t = std::clamp(t_, 0.f, 1.f), u = x - p.x - dx * t, v = y - p.y - dy * t, away = std::sqrt(u * u + v * v); if (away >= near_) continue;
        near_ = away; z = p.z + (q.z - p.z) * t - .12f + (e.cut ? 0.f : verge(p, dx * v > dy * u, away, x, y)); d = away - p.half; rim = p.half - e.core; cut = e.cut; next = e.next; const float on = (e.flat & 1) && t_ < 0 ? -t_ * l : (e.flat & 2) && t_ > 1 ? (t_ - 1) * l : 0; if (on > .01f) d = std::hypot(on, std::max(0.f, std::sqrt(std::max(0.f, away * away - on * on)) - p.half)); // it stops short here
    }
    done(); return o;
}
float open_land(float x, float y) { return g_within ? height(x, y) - smooth_at(g_dug, x, y) : height(x, y); } // what a road and its banks are measured by: the land as it is; while a strip is given back (dug.inl) as it was before any road lay there
bool g_beds = false; // the land beside the roads is right already (rise.inl has moved it): only the beds are laid, their banks stay as they are
constexpr float kBankEnd = 2.4f; // less than between two of the places find_parts looks at
void fit_land(const Run& r_, int way_, int ring = 0, int piece = -1, bool look_first = false) // look_first: where the land is right already nothing is done. Under the road the land is the road's height (a hand lower), then a soft bank. Another road's bed stays as it is: the bank fades out before it, and where two beds meet the lower one counts; but a road itself counts more than the strip beside another one. Behind the mouths of tunnels the hill stays. Where a bridge over the sea goes on (beach: 1 at the beginning, 2 at the end) the bank ends after kBankEnd: else the land would grow out to sea a little more each time a road is touched
{
    const Digs digs; const std::vector<Bed>& all = r_.b; const std::vector<Gate>& mouths = r_.mouths; const float bank_ = g_beds ? 0 : r_.bank; const bool cut = r_.cut; const int beach = r_.beach; if (all.empty()) return; const int keep = g_set.steep; g_set.steep = 0; float w0 = 9e9f, s0 = 9e9f, e0 = -9e9f, n0 = -9e9f; for (size_t i = r_.first; i < all.size() && i <= r_.last; ++i) { const Bed& b = all[i]; const float r = b.half + bank_ + b.more; w0 = std::min(w0, b.x - r); s0 = std::min(s0, b.y - r); e0 = std::max(e0, b.x + r); n0 = std::max(n0, b.y + r); } const std::vector<Beside> round_ = other_beds(way_, ring, w0, s0, e0, n0, piece);
    const Way* const mine = way(way_); const float core = cut || !(mine || ring) ? 9e9f : mine ? std::min(core_of(*mine), all[0].half) : all[0].half - 2;
    // where the land under the road is right already, its banks stay as they are: else they became flatter beside the road and steeper farther out each time it was touched
    std::vector<std::array<float, 2>> fresh(all.size(), {1.f, 1.f}); float worst = 0; // on its right and on its left
    struct At { float best = 9e9f, want = 0, half = 0, bank = 0, past = 0, fresh = 1; size_t k = 0; };
    std::vector<size_t> ks; const auto reach_ = [&](float x0, float y0, float x1, float y1, bool banks) { ks.clear(); for (size_t k = 0; k + 1 < all.size(); ++k) { const Bed &p = all[k], &q = all[k + 1]; const float r = banks ? p.half + bank_ + std::max(p.more, q.more) : p.half; if (std::max(p.x, q.x) + r > x0 && std::min(p.x, q.x) - r < x1 && std::max(p.y, q.y) + r > y0 && std::min(p.y, q.y) - r < y1) ks.push_back(k); } }; // its stretches near this square: also those of a road that comes back beside itself, so every metre belongs to just one
    const auto at_ = [&](float x, float y) {
        At o; if (all.size() < 2) { const Bed& b = all[0]; o.best = std::hypot(x - b.x, y - b.y); o.want = b.z - .12f + verge(b, false, o.best, x, y); o.half = b.half; o.bank = bank_ + b.more; o.fresh = fresh[0][0]; return o; }
        float near_ = 9e18f; for (const size_t k : ks) { const Bed &p = all[k], &q = all[k + 1]; const float dx = q.x - p.x, dy = q.y - p.y, t_ = ((x - p.x) * dx + (y - p.y) * dy) / std::max(1e-3f, dx * dx + dy * dy), t = std::clamp(t_, 0.f, 1.f), u = x - p.x - dx * t, v = y - p.y - dy * t, d = u * u + v * v; if (d >= near_) continue; near_ = d; o.k = k; o.past = (beach & 1) && k == 0 && t_ < 0 ? -t_ * std::hypot(dx, dy) : (beach & 2) && k + 2 == all.size() && t_ > 1 ? (t_ - 1) * std::hypot(dx, dy) : 0; o.want = p.z + (q.z - p.z) * t - .12f; o.half = p.half; o.bank = bank_ + p.more + (q.more - p.more) * t; const size_t side = dx * (y - p.y) - dy * (x - p.x) > 0; o.fresh = fresh[k][side] + (fresh[k + 1][side] - fresh[k][side]) * t; }
        if (near_ < 8e18f) { o.best = std::sqrt(near_); if (!cut) { const Bed &p = all[o.k], &q = all[o.k + 1]; o.want += verge(p, (q.x - p.x) * (y - p.y) > (q.y - p.y) * (x - p.x), o.best, x, y); } } return o;
    };
    const auto behind = [&](const At& n, float x, float y) { for (const Gate& g : mouths) if (const float in_ = into(g, x, y); in_ > 0 && in_ < 45 && (std::hypot(g.x - all[0].x, g.y - all[0].y) < .1f ? n.k : all.size() - 1 - n.k) < 7) return true; return false; }; // the hill behind a mouth. A part of the road farther away, that runs back beside its own tunnel, is dug free as everywhere
    const bool foot = mine && mine->look.foot; const auto target = [&](const At& n, const Low& l) { return foot ? std::min({l.deck, n.want, l.core, l.rim}) : std::min(l.deck, n.best <= core ? std::min(n.want, cut ? l.bed() : l.core) : l.core < 9e8f ? l.core : std::min(n.want, l.rim)); }; // one order for all of them, so it doesn't matter which road is fitted last
    for (size_t i = r_.first; i < all.size() && i <= r_.last; ++i) {
        const Bed &b = all[i], &p = all[i ? i - 1 : 0], &q = all[std::min(i + 1, all.size() - 1)]; const float l = std::hypot(q.x - p.x, q.y - p.y), dx = l > .01f ? (q.x - p.x) / l : 0, dy = l > .01f ? (q.y - p.y) / l : 1, r = r_.corner ? b.half - .4f : std::max(.5f, b.half - 2); float off[2]{};
        std::vector<Beside> near_; for (const Beside& e : round_) { const float w = b.half + std::max(e.a.half, e.b.half) + 1; if (std::max(e.a.x, e.b.x) + w > b.x && std::min(e.a.x, e.b.x) - w < b.x && std::max(e.a.y, e.b.y) + w > b.y && std::min(e.a.y, e.b.y) - w < b.y) near_.push_back(e); } reach_(b.x - b.half, b.y - b.half, b.x + b.half, b.y + b.half, false);
        const auto look = [&](float u, float v, float s) { const float x = std::round(u), y = std::round(v); const At n = at_(x, y); if (n.best > n.half || n.past > 0 || behind(n, x, y) || allow_at(static_cast<int>(x), static_cast<int>(y)) < 1) return; const float to = target(n, other_low(near_, x, y)), d = open_land(x, y) - to; float o = cut ? d : std::fabs(d); if (g_within) { const float now_ = height(x, y) - to; o = std::max(o, cut ? now_ : std::fabs(now_)); } /* or the land was right, and the bank of a road that was laid just before changed it */ if (s <= 0) off[0] = std::max(off[0], o); if (s >= 0) off[1] = std::max(off[1], o); };
        for (const float s : {-1.f, -.5f, 0.f, .5f, 1.f}) { look(b.x - dy * r * s, b.y + dx * r * s, all.size() == 1 ? 0 : s); if (all.size() == 1) look(b.x + dx * r * s, b.y + dy * r * s, 0); } for (const float o_ : off) worst = std::max(worst, o_); for (int s = 0; s < 2; ++s) fresh[i][static_cast<size_t>(s)] = g_beds ? 0.f : std::clamp((off[s] - .08f) / .25f, 0.f, 1.f);
    }
    if (look_first && (!r_.corner || worst < .02f) && std::none_of(fresh.begin(), fresh.end(), [](const auto& f) { return f[0] > 0 || f[1] > 0; })) { g_set.steep = keep; return; }
    if (all.size() > 1) for (const bool last : {false, true}) { const Bed& b = last ? all.back() : all.front(); bool ends = beach & (last ? 2 : 1); for (const Gate& g : mouths) ends |= std::hypot(g.x - b.x, g.y - b.y) < .1f; if (!ends) continue; const auto no = [&](size_t i) { return last ? all.size() - 1 - i : i; }; size_t k = 1; while (k + 1 < all.size() && std::hypot(all[no(k)].x - b.x, all[no(k)].y - b.y) < 2) ++k; for (size_t i = 0; i < k; ++i) fresh[no(i)] = fresh[no(k)]; } // at a mouth, and where a bridge over the sea goes on, the land beside this place is another one
    for (size_t a = 0; a + 1 < all.size() || a == 0; a += 12) { // piece by piece, so that a long road stays quick; every metre belongs to the piece it is nearest to
        const size_t e = std::min(all.size(), a + 13); if (a >= r_.last || a + 12 <= r_.first) { if (e == all.size()) break; continue; } float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; for (size_t i = std::max(a, r_.first); i < e && i <= r_.last; ++i) { const float r = all[i].half + bank_ + all[i].more; x0 = std::min(x0, all[i].x - r); y0 = std::min(y0, all[i].y - r); x1 = std::max(x1, all[i].x + r); y1 = std::max(y1, all[i].y + r); }
        std::vector<Beside> others; for (const Beside& q : round_) { const float r = std::max(q.a.half, q.b.half) + 6; if (std::max(q.a.x, q.b.x) + r > x0 && std::min(q.a.x, q.b.x) - r < x1 && std::max(q.a.y, q.b.y) + r > y0 && std::min(q.a.y, q.b.y) - r < y1) others.push_back(q); } reach_(x0, y0, x1, y1, true);
        over(x0, y0, x1, y1, [&](int i, int j, float z, const float*, int) -> float {
            const float x = static_cast<float>(i), y = static_cast<float>(j); const At n = at_(x, y); if (n.k < a || n.k >= a + 12 || n.k < r_.first || n.k >= r_.last || behind(n, x, y) || n.best >= n.half + n.bank || n.past >= (cut ? .01f : kBankEnd) || (cut && z <= n.want)) return 0;
            const float ends = n.past > 0 ? (1 - ease((n.past - kBankEnd / 2) / (kBankEnd / 2))) * n.fresh : 1.f; /* a step on under the bridge it is as high still: nothing to look through where the two meet */ const Low l = others.empty() ? Low{} : other_low(others, x, y);
            if (n.best <= n.half) return (target(n, l) - z) * ends; if (l.out <= 0) return std::min(0.f, std::min(l.bed(), l.deck) - z); if (l.next <= 0) return 0; /* it is fitted right after this one, or has been just now. Dug from here it had no bank: a wall of grass beside it */
            return std::min((n.want - z) * ease(1 - (n.best - n.half) / n.bank) * (l.out < 6 ? ease(l.out / 6) : 1.f) * (l.next < 9e8f ? ease(1 - (n.best - n.half - l.next) / 4) : 1.f) * ends * (n.past > 0 ? 1.f : n.fresh), std::max(0.f, l.deck - z)); });
        if (e == all.size()) break;
    }
    g_set.steep = keep;
}
bool old_there(int index) { if (std::find(g_roads.removed.begin(), g_roads.removed.end(), index) != g_roads.removed.end()) return false; for (const Way& w : g_roads.ways) if (std::find(w.replaces.begin(), w.replaces.end(), index) != w.replaces.end()) return false; return true; }
int arms(int id) { int k = 0; for (const Way& w : g_roads.ways) k += (w.from == id) + (w.to == id); return k; }
float long_(const Way& w) { const std::vector<Dot> d = dots(w.p, 3); return d.empty() ? 0 : d.back().s; }
int all_arms(const Node& n, float* width = nullptr) // the island's own roads count too: one that ends here once, one that passes twice. width: of one of those
{
    int k = arms(n.id); if (n.old < 0) return k; int ends = 0; for (const Guide& g : g_guides) if (g.p.size() > 1 && old_there(g.index)) for (const auto& e : {g.p.front(), g.p.back()}) if (flat(e.data(), n.at) < 2 && std::fabs(e[2] - n.at[2]) < 2) { ++ends; if (width) *width = g.width; }
    return k + (ends ? ends : 2);
}
// ---- the width: where just two roads of different widths go on into each other, the wider one narrows softly to the other one's width ----
struct Taper { float len = 0, half = 0, mid = 0; }; // the last len metres before that end; the half width and the middle strip at the end itself
Taper taper_to(const Look& wide, float half, float mid, float road) { const float less = wide.width() / 2 - half; if (less < .1f) return {}; return {std::min(std::clamp(less * 9, 10.f, 60.f), road * .45f), half, mid}; }
Taper taper_at(const Way& w, bool end, float road)
{
    const Node* const n = node(end ? w.to : w.from); float g = 0; if (!n || n->ring || w.from == w.to || all_arms(*n, &g) != 2) return {};
    for (const Way& o : g_roads.ways) if (o.id != w.id && (o.from == n->id || o.to == n->id)) return taper_to(w.look, o.look.width() / 2, o.look.back ? o.look.mid : 0, road);
    return g > 0 ? taper_to(w.look, g / 2, g >= 15 ? 1.f : 0.f, road) : Taper{};
}
void width_at(const Look& l, const Taper& a, const Taper& b, float s, float road, float* half, float* mid)
{
    *half = l.width() / 2; *mid = l.mid; const float whole = *half; const auto near_ = [&](const Taper& t, float away) { if (t.len <= 0 || away >= t.len) return; const float k = 1 - ease(away / t.len); *half -= (whole - t.half) * k; *mid += (std::min(t.mid, l.mid) - l.mid) * k; }; near_(a, s); near_(b, road - s);
}
std::vector<Gate> gates_of(const Way& w) // the mouths of a road's tunnels
{
    std::vector<Gate> o; if (std::none_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; })) return o; const std::vector<Dot> d = dots(w.p, 2); if (d.size() < 2) return o; const float len = d.back().s; const Level lv = level_of(w); const Taper t0 = taper_at(w, false, len), t1 = taper_at(w, true, len);
    const auto high = [&](float s) { size_t k = 1; while (k + 1 < d.size() && d[k].s < s) ++k; const Dot &a = d[k - 1], &b = d[k]; return level_z(lv, s, len, a.at[2] + (b.at[2] - a.at[2]) * std::clamp((s - a.s) / std::max(.01f, b.s - a.s), 0.f, 1.f)); }; // how high the road lies there
    for (size_t i = 0; i + 1 < w.parts.size(); ++i) { const bool in = w.parts[i + 1].kind == 2; if (in == (w.parts[i].kind == 2)) continue; const float s = w.parts[i].until * len; size_t k = 1; while (k + 1 < d.size() && d[k].s < s) ++k; const Dot &a = d[k - 1], &b = d[k]; const float t = std::clamp((s - a.s) / std::max(.01f, b.s - a.s), 0.f, 1.f), l = std::max(.01f, flat(a.at, b.at)), g = in ? 1.f : -1.f;
        Gate q; q.x = a.at[0] + (b.at[0] - a.at[0]) * t; q.y = a.at[1] + (b.at[1] - a.at[1]) * t; q.z = high(s); q.fall = std::clamp(high(std::clamp(s - g * kPorch, 0.f, len)) - q.z, -1.5f, 1.5f); q.nx = (b.at[0] - a.at[0]) / l * g; q.ny = (b.at[1] - a.at[1]) / l * g; float half = 0, mid = 0; width_at(w.look, t0, t1, s, len, &half, &mid); q.half = half + w.look.side() + .05f; /* as wide as it is just there */ q.way = w.id; q.s = s; q.round = w.look.round; q.walk = w.look.walk; q.tall = w.look.tall; o.push_back(q); }
    return o;
}
std::string mouths_text() // for the builder: where the land has to be open. Empty when there is no tunnel
{
    std::string o; char t[160]; for (const Way& w : g_roads.ways) for (const Gate& g : gates_of(w)) { std::snprintf(t, sizeof t, "%s[%.3f, %.3f, %.5f, %.5f, %.3f, %.3f]", o.empty() ? "" : ", ", g.x, g.y, g.nx, g.ny, g.half, g.z); o += t; } return o;
}
template <class Take> bool road_at(float x, float y, int kind, Take take) // every road of this kind (1 bridge, 2 tunnel) at this place, until take(how high it lies there, the road) has enough
{
    for (const Way& w : g_roads.ways) {
        if (std::none_of(w.parts.begin(), w.parts.end(), [&](const Stretch& q) { return q.kind == kind; })) continue; const float half = w.look.width() / 2 + (kind == 2 ? w.look.side() - .2f : -.6f); bool close = false; for (size_t i = 0; i + 1 < w.p.size() && !close; ++i) close = std::hypot(w.p[i].at[0] - x, w.p[i].at[1] - y) < flat(w.p[i].at, w.p[i + 1].at) * 1.5f + half + 20; if (!close) continue;
        std::vector<Dot> d = dots(w.p, 3); rounded(w, d); const float len = std::max(.1f, d.back().s); const Level lv = level_of(w); const Taper t0 = taper_at(w, false, len), t1 = taper_at(w, true, len); for (size_t i = 1; i < d.size(); ++i) { const Dot &a = d[i - 1], &b = d[i]; const float dx = b.at[0] - a.at[0], dy = b.at[1] - a.at[1], t = std::clamp(((x - a.at[0]) * dx + (y - a.at[1]) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f), s = a.s + (b.s - a.s) * t, far_ = std::hypot(x - a.at[0] - dx * t, y - a.at[1] - dy * t); if (kind_at(w, s / len) != kind || far_ > half) continue; float wide = 0, mid = 0; width_at(w.look, t0, t1, s, len, &wide, &mid); if (far_ > half - w.look.width() / 2 + wide) continue; /* narrower there */ if (take(level_z(lv, s, len, a.at[2] + (b.at[2] - a.at[2]) * t), w)) return true; }
    }
    return false;
}
bool in_room(float x, float y, float z, float* road, float* tall); // halls.inl: the room where tunnels meet
bool in_tube(float x, float y, float z, float* road, float* tall = nullptr) { return road_at(x, y, 2, [&](float r, const Way& w) { if (z < r - 1 || z > r + w.look.tall + .6f) return false; *road = r; if (tall) *tall = w.look.tall; return true; }) || in_room(x, y, z, road, tall); } // is this place inside of a tunnel? road: how high the road lies there; tall: how high the tunnel is
bool under_me(float x, float y, float z, float* road) // the road somebody at this place would stand on: the one of the tunnel they are in, or the highest bridge below them
{
    if (in_tube(x, y, z, road)) return true; float best = -1e9f; road_at(x, y, 1, [&](float r, const Way&) { if (r < z + 1 && r > best) best = r; return false; }); if (best < std::max(height(x, y), water_top(x, y))) return false; *road = best; return true;
}
void hollows(std::vector<Bed>& b) // the land is drawn in straight lines of up to 2.8 m. Where the road runs through a sharp hollow they would cut across it, and a thread of grass lay over the asphalt: there the bed is deeper, by as much as such a line can be over it. The road's edges reach .9 down, so nothing shows beside it
{
    if (b.size() < 3) return; constexpr float kLine = 2.84f, kMost = .6f; struct Deep { float s, down; }; std::vector<Deep> l; std::vector<float> at_(b.size(), 0.f); for (size_t k = 1; k < b.size(); ++k) at_[k] = at_[k - 1] + std::hypot(b[k].x - b[k - 1].x, b[k].y - b[k - 1].y);
    for (size_t k = 1; k + 1 < b.size(); ++k) { const float a = at_[k] - at_[k - 1], c = at_[k + 1] - at_[k]; if (a < .2f || c < .2f) continue; const float turn = (b[k + 1].z - b[k].z) / c - (b[k].z - b[k - 1].z) / a; if (const float down = turn * kLine / 4 - .07f; down > .01f) l.push_back({at_[k], std::min(down, kMost)}); } if (l.empty()) return;
    std::vector<Bed> o; std::vector<float> s_; const auto put = [&](const Bed& e, float s) { o.push_back(e); s_.push_back(s); }; std::vector<float> more; for (const Deep& e : l) more.push_back(e.s - kLine / 2), more.push_back(e.s + kLine / 2); std::sort(more.begin(), more.end()); size_t n = 0; put(b[0], 0);
    for (size_t k = 1; k < b.size(); ++k) { for (; n < more.size() && more[n] < at_[k] - .3f; ++n) if (more[n] > s_.back() + .3f) { const float t = (more[n] - at_[k - 1]) / (at_[k] - at_[k - 1]); const Bed &p_ = b[k - 1], &q = b[k]; Bed m = t < .5f ? p_ : q; m.x = p_.x + (q.x - p_.x) * t; m.y = p_.y + (q.y - p_.y) * t; m.z = p_.z + (q.z - p_.z) * t; m.more = p_.more + (q.more - p_.more) * t; put(m, more[n]); } put(b[k], at_[k]); }
    for (size_t k = 1; k + 1 < o.size(); ++k) { float down = 0; for (const Deep& e : l) if (std::fabs(e.s - s_[k]) < kLine / 2 + .35f) down = std::max(down, e.down); o[k].z -= down; } b = std::move(o);
}
std::vector<Run> runs_of(const Way& w, bool banks) // the pieces of land a road is fitted into: as wide as the road is at most, so the land still fits when the road beside it is changed later. banks: also how wide its banks have to be
{
    std::vector<Run> all; std::vector<Dot> d = dots(w.p, 2.5f); if (d.size() < 2) return all; rounded(w, d); const float len = d.back().s, bent[2] = {bend_at(w, false), bend_at(w, true)}; const Level lv = level_of(w); if (banks || g_runs_kept) { finer(lv, len, d); if (bent[0] + bent[1] > 0) closer(w, bent, d); } /* only while land is fitted: whoever compares the beds of a road at two heights needs the same places in both */ Run r; const bool fits = banks || g_runs_kept; const auto done = [&](int to_sea = 0) { r.beach |= to_sea; if (fits && !r.cut) hollows(r.b); if (r.b.size() > 1 || (!r.b.empty() && r.mouths.empty() && !r.cut)) all.push_back(std::move(r)); r = {}; };
    const auto point = [&](std::vector<Dot>& v, float s) { for (size_t k = 1; k < v.size(); ++k) if (v[k].s >= s - .05f) { if (v[k].s < s + .05f) { v[k].s = s; return; } if (v[k - 1].s > s - .05f) { v[k - 1].s = s; return; } Dot m = v[k - 1]; const float t = (s - m.s) / (v[k].s - m.s); for (int j = 0; j < 3; ++j) m.at[j] += (v[k].at[j] - m.at[j]) * t; m.s = s; v.insert(v.begin() + static_cast<std::ptrdiff_t>(k), m); return; } }; // one more point, just here
    std::vector<Dot> over_ = d; // for the bridges
    if (w.look.sits != AsBridge) {
        { size_t i = 0; const size_t last = d.size() - 1; const std::vector<Dot> e_ = d; const bool near_ = banks || g_runs_kept; std::erase_if(d, [&](const Dot& e) { const size_t k = i++; if (k % 2 == 0 || k == last || (near_ && std::fabs((e_[k - 1].at[2] + e_[k + 1].at[2]) / 2 - e.at[2]) > .012f)) return false; /* over a hilltop or through a hollow, too */ for (int n = 0; n < 2; ++n) if (const float away = n ? len - e.s : e.s; away < bent[n] || (lv.cut[n] > 0 && (away > lv.cut[n] - 3 || !lv.along[n].empty()) && away < lv.cut[n] + lv.run[n] + 3)) return false; return true; }); } // every 5 m; closer together where it goes from a junction's height to its own, else the land came through the road there
        std::vector<float> out, in; // where it goes out over the sea, and where it comes back to the land: there it gets a point, so the land goes just as far as the road lies on it
        if (w.look.sits == OnGround || w.look.sits == Through) for (size_t i = 0; i + 1 < w.parts.size(); ++i) if (w.parts[i].kind + w.parts[i + 1].kind == 1) { const float s = w.parts[i].until * len; (w.parts[i].kind ? in : out).push_back(s); point(d, s); }
        const auto is = [](const std::vector<float>& v, const Dot& e) { return std::find(v.begin(), v.end(), e.s) != v.end(); }; const std::vector<Gate> gates = gates_of(w); const float half = w.look.width() / 2 + std::max(gates.empty() ? 1.5f : 1 + w.look.side(), walk_out(w.look) + 1.5f); size_t next = 0;
        const std::vector<std::array<float, 2>> gaps_ = w.look.foot ? foot_gaps(w) : std::vector<std::array<float, 2>>{}; for (const auto& g : gaps_) point(d, g[0] - .5f), point(d, g[1] + .5f); // there a road goes through it: that land is the road's
        const float up_[2] = {walk_on(w.look, false) ? w.look.width() / 2 : 0.f, walk_on(w.look, true) ? w.look.width() / 2 : 0.f}; const auto mouth = [&](const Gate& g) { r.b.push_back({g.x, g.y, g.z, half, 0}); r.mouths.push_back(g); };
        const bool spare = std::find(g_in_hand.begin(), g_in_hand.end(), w.id) == g_in_hand.end(); bool under = false; const std::vector<char> hid = spare ? under_hills(w, d, lv, len) : std::vector<char>{}; size_t nth = 0; const auto held = [&](const Dot& e) { return w.look.walked() && way_off(e.at, nullptr); }; if (held(d.front())) r.beach = 1; /* a footbridge goes on there: no bank out into its stream */
        for (const Dot& e : d) { // piece by piece between the mouths: the land is dug down to them, and not a step further
            if (std::any_of(gaps_.begin(), gaps_.end(), [&](const auto& g) { return e.s > g[0] - .45f && e.s < g[1] + .45f; })) { ++nth; done(); continue; }
            if (const size_t i = nth++; spare && hid[i]) { if (!under) done(r.b.empty() ? 0 : 2); under = true; continue; } const bool out_again = under; under = false;
            while (next < gates.size() && gates[next].s <= e.s) { const Gate& g = gates[next++]; if (kind_at(w, (g.s + .06f) / len) != 2) { done(); mouth(g); } else { if (!r.b.empty()) mouth(g); done(); } } if (next && e.s - gates[next - 1].s < .1f) continue; // from a bridge straight into the hill, or out of it: there is nothing to fit
            const Bed bed{e.at[0], e.at[1], level_z(lv, e.s, len, e.at[2]) + (w.look.foot ? kFootUp : 0.f), half, banks && (w.look.sits == OnGround || w.look.sits == Through || !gates.empty()) ? std::clamp(std::fabs(e.at[2] - open_land(e.at[0], e.at[1])) * 2 - 6, 0.f, 90.f) : 0, {up_[0], up_[1]}};
            if (out_again && r.b.empty()) r.beach = 1; if (is(out, e)) { r.b.push_back(bed); done(2); } else if (is(in, e)) { done(); r.b.push_back(bed); r.beach = 1; } else if (kind_at(w, e.s / len) == 0) r.b.push_back(bed); else done();
        }
        done(held(d.back()) ? 2 : 0);
    }
    corner_beds(w, banks, all); if (w.look.sits == ByHeight) return all; // no land on the deck of a bridge; below it the land stays as it is, and so does what carries the road before and behind it
    const auto deck = [&](float s0, float s1) { if (s0 > .1f) point(over_, s0); if (s1 < len - .1f) point(over_, s1); const bool spare = std::find(g_in_hand.begin(), g_in_hand.end(), w.id) == g_in_hand.end(); int from = s0 > .1f ? 1 : 0; const auto end_ = [&](int to) { r.cut = true; r.bank = 5; done(from | to); from = 1; };
        const std::vector<char> hid = spare ? under_hills(w, over_, lv, len) : std::vector<char>{}; size_t nth = 0; for (const Dot& e : over_) if (const size_t i = nth++; e.s > s0 - .01f && e.s < s1 + .01f) { const float z = level_z(lv, e.s, len, e.at[2]); if (spare && hid[i]) { if (!r.b.empty()) end_(2); from = 1; continue; } r.b.push_back({e.at[0], e.at[1], z, w.look.width() / 2 + 1.5f}); } end_(s1 < len - .1f ? 2 : 0); };
    if (w.look.sits == AsBridge) deck(0, len); else for (size_t i = 0; i < w.parts.size(); ++i) if (w.parts[i].kind == 1) deck(i ? w.parts[i - 1].until * len : 0, std::min(1.f, w.parts[i].until) * len);
    return all;
}
bool covered(const Way& w) { const std::vector<Gate> g = gates_of(w); const std::vector<Dot> d = dots(w.p, 4); const float len = std::max(.1f, d.back().s); return std::any_of(d.begin(), d.end(), [&](const Dot& e) { return height(e.at[0], e.at[1]) > e.at[2] + 2.5f && kind_at(w, e.s / len) != 2 && std::none_of(g.begin(), g.end(), [&](const Gate& q) { return std::fabs(q.s - e.s) < 6; }); }); } // a hill lies over it: it was built there later, or the road was lowered into it in an older version. A tunnel isn't meant
bool buried(const Way& w) { return w.look.sits == AsBridge && covered(w); }
std::vector<int> come_up(const std::vector<int>& ids); void fit_ring(const Node& n); // points.inl
void fit_way(const Way& w, bool look_first = false) { const KeepRuns keep; const KeepMeets meets; int nth = 0; for (const Run& r : runs_of(w, !g_beds)) fit_land(r, w.id, 0, nth++, look_first || r.corner); }
bool foot_beside(const Way& w, const std::vector<int>& ids); // walks.inl
constexpr float kRoof = .6f, kRoofEdge = 1.5f, kRoofBank = 9, kRoofSteep = 2; // so much land lies over the ceiling of a tunnel at the least, also so far beside it. From there it goes down again, so steeply, for so far at the most
void roof_land(const Way& w) // on a steep mountain side a little gully can reach down under the ceiling of a tunnel at its lower side: inside of it one saw the rock, or the sky. There the land is filled up. It stays free in front of the mouths, and under and over the beds of roads. Only for a road that is led straight through: one that goes down with its land, step by step, has to find it as it was on its way up
{
    if (w.look.sits != Through || !has_tunnel(w)) return; const Digs digs; std::vector<Dot> d = dots(w.p, 2); if (d.size() < 2) return; rounded(w, d); const float len = std::max(.1f, d.back().s), half = w.look.width() / 2 + w.look.side() + kRoofEdge, up = w.look.tall + kRoof, far_ = half + kRoofBank; const Level lv = level_of(w); const std::vector<Gate> g = gates_of(w);
    std::vector<std::array<float, 3>> l; std::vector<Gate> ends; const int keep = g_set.steep; const auto fill = [&] {
        for (size_t a = 0; a + 1 < l.size(); a += 12) {
            const size_t e = std::min(l.size(), a + 13); float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; bool low = false; for (size_t i = a; i < e; ++i) { const auto &p = l[i], &q = l[i ? i - 1 : 0], &r = l[std::min(i + 1, l.size() - 1)]; const float n = std::max(.01f, std::hypot(r[0] - q[0], r[1] - q[1])), u = (r[0] - q[0]) / n, v = (r[1] - q[1]) / n; for (float s = -half; s <= half && !low; s += 1) low = height(p[0] - v * s, p[1] + u * s) < p[2] + up; x0 = std::min(x0, p[0] - far_); y0 = std::min(y0, p[1] - far_); x1 = std::max(x1, p[0] + far_); y1 = std::max(y1, p[1] + far_); } if (!low) continue;
            const std::vector<Beside> others = other_beds(w.id, 0, x0, y0, x1, y1, 9999); g_set.steep = 0;
            over(x0, y0, x1, y1, [&](int i, int j, float z, const float*, int) -> float {
                const float x = static_cast<float>(i), y = static_cast<float>(j); float want = -9e9f; for (const Gate& q : ends) if (into(q, x, y) < 0 && std::hypot(x - q.x, y - q.y) < far_ + 6) return 0; // in front of the mouth
                for (size_t k = a; k + 1 < e; ++k) { const auto &p = l[k], &q = l[k + 1]; const float dx = q[0] - p[0], dy = q[1] - p[1], t = std::clamp(((x - p[0]) * dx + (y - p[1]) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f), away = std::hypot(x - p[0] - dx * t, y - p[1] - dy * t); if (away < far_) want = std::max(want, p[2] + (q[2] - p[2]) * t + up - std::max(0.f, away - half) * kRoofSteep); }
                if (want <= z) return 0; const Low o = others.empty() ? Low{} : other_low(others, x, y); if (o.out <= 0 || o.next <= 0) want = std::min(want, o.bed()); return std::max(0.f, std::min(want, o.deck) - z); });
            g_set.steep = keep; }
        l.clear(); ends.clear(); };
    size_t next = 0; for (const Dot& e : d) { while (next < g.size() && g[next].s <= e.s) { const Gate& q = g[next++]; const bool out = !l.empty(); l.push_back({q.x, q.y, q.z}); ends.push_back(q); if (out) fill(); } if (kind_at(w, e.s / len) == 2) l.push_back({e.at[0], e.at[1], level_z(lv, e.s, len, e.at[2])}); } fill();
}
float drawn_land(float x, float y) // the land as the game draws it: straight between points that lie 2 m apart. Each square of them can be split in two ways: the lower one
{
    const float X = 2 * std::floor(x / 2), Y = 2 * std::floor(y / 2), u = (x - X) / 2, v = (y - Y) / 2, a = height(X, Y), b = height(X + 2, Y), c = height(X, Y + 2), d = height(X + 2, Y + 2); return std::min(u > v ? a + (b - a) * u + (d - b) * v : a + (c - a) * v + (d - c) * u, u + v < 1 ? a + (b - a) * u + (c - a) * v : d + (c - d) * (1 - u) + (b - d) * (1 - v));
}
constexpr float kFace = 5.6f, kFaceFlat = 3.6f, kFaceDeep = 24; // behind the front of a tunnel the land lies at most so much higher than the ceiling, for so far into the hill. From there it goes up, steeper and steeper: so much further back nothing is touched any more
bool g_faces = true; // tests look at the land without them, too
void face_land(const Way& w) // where a cliff stands right behind a tunnel's front, the land is open from the road's bed up to the edge of the cliff, and the concrete that closes it climbed up there like a flame, 28 m high. So the cliff steps back over the front, as where somebody cuts into the rock for a tunnel. And where the road comes out of a cliff right onto a bridge, the land is open below it, down to the foot of the cliff: there a sill of rock comes out under the front. Only for a road that is led straight through, as above
{
    if (!g_faces || w.look.sits != Through || !has_tunnel(w)) return; const Digs digs; const int keep = g_set.steep; const auto slope = [](float m) { return m * (2.5f + m * .25f); };
    for (const Gate& q : gates_of(w)) {
        const float most = q.z + q.tall + kFace, sill = q.z + std::min(0.f, q.fall) - .5f, out = q.half + 4; const auto place = [&](float d, float s, float* o) { o[0] = q.x + q.nx * d - q.ny * s; o[1] = q.y + q.ny * d + q.nx * s; }; float e[2]; bool high = false, low = false; for (float d = 1; d <= kFaceFlat; d += 1) for (float s = -out; s <= out; s += 1) { place(d, s, e); high |= height(e[0], e[1]) > most + .1f; place(1 - d, s, e); low |= height(e[0], e[1]) < sill - .1f; }
        for (const bool up : {true, false}) if (up ? high : low) {
            float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; for (const float d : {0.f, (kFaceFlat + kFaceDeep) * (up ? 1.f : -1.f)}) for (const float s : {-out - kFaceDeep, out + kFaceDeep}) place(d, s, e), x0 = std::min(x0, e[0]), y0 = std::min(y0, e[1]), x1 = std::max(x1, e[0]), y1 = std::max(y1, e[1]); const std::vector<Beside> others = other_beds(w.id, 0, x0, y0, x1, y1, 9999); g_set.steep = 0;
            over(x0, y0, x1, y1, [&](int i, int j, float z, const float*, int) -> float {
                const float x = static_cast<float>(i), y = static_cast<float>(j), d = into(q, x, y); if ((d > 0) != up) return 0; const float m = std::hypot(std::max(0.f, std::fabs(d) - kFaceFlat), std::max(0.f, beside(q, x, y) - out)); if (m >= kFaceDeep) return 0;
                if (!up) { float want = sill - slope(m); if (want <= z) return 0; const Low o = others.empty() ? Low{} : other_low(others, x, y); if (o.out <= 0 || o.next <= 0) want = std::min(want, o.bed()); return std::max(0.f, std::min(want, o.deck) - z); } // the beds of other roads stay free
                float least = most + slope(m); if (z <= least) return 0; for (const Beside& n : others) if (!n.cut && std::max(into(q, n.a.x, n.a.y), into(q, n.b.x, n.b.y)) > .5f) { const float u = n.b.x - n.a.x, v = n.b.y - n.a.y, t = std::clamp(((x - n.a.x) * u + (y - n.a.y) * v) / std::max(1e-3f, u * u + v * v), 0.f, 1.f), away = std::hypot(x - n.a.x - u * t, y - n.a.y - v * t); least = std::max(least, n.a.z + (n.b.z - n.a.z) * t - std::max(0.f, away - std::max(n.a.half, n.b.half) - 1.5f) * 1.5f); }
                (void)road_at(x, y, 2, [&](float at_, const Way& t) { if (t.id != w.id) least = std::max(least, at_ + t.look.tall + kCover + kRoof); return false; }); return std::min(0.f, least - z); }); // the ground of a road that lies higher stays, with its bank, and what lies over another tunnel
            g_set.steep = keep; } }
}
void fit_ways(const std::vector<int>& ids, bool look_first = false) // these roads, and those that meet them: a new junction lifts or lowers their ends too
{
    std::vector<int> all = ids; const auto met = [&] { const std::vector<int> l = all; for (const int id : l) for (const Way& w : g_roads.ways) if (w.id == id) for (const Way& o : g_roads.ways) if ((o.from == w.from || o.to == w.from || o.from == w.to || o.to == w.to) && std::find(all.begin(), all.end(), o.id) == all.end()) all.push_back(o.id); }; met();
    const InHand hand(look_first ? std::vector<int>{} : ids); std::vector<int> under; if (!look_first) for (const int id : ids) if (const Way* const w = way(id); w && buried(*w)) under.push_back(id); if (!under.empty()) { const std::vector<int> rings = come_up(under); met(); for (const int n : rings) fit_ring(*node(n)); } // it goes over the hill, as every bridge does. Fitted where it lies, it would dig the whole hill away
    if (!look_first) { std::vector<int> done; for (const int id : ids) if (const Way* const w = way(id)) for (const int n : {w->from, w->to}) if (const Node* const q = node(n); q && pad(*q) && std::find(done.begin(), done.end(), n) == done.end() && height(q->at[0], q->at[1]) < q->at[2] + kHidden && ring_bed(*q).up[0] > 0) done.push_back(n), fit_ring(*q); } // the land comes up beside the sidewalk round a roundabout, whoever gave it one
    const KeepRuns keep; const KeepMeets meets; for (const int id : all) for (const Way& w : g_roads.ways) if (w.id == id) fit_way(w, look_first); for (const Way& w : g_roads.ways) if (w.look.foot && std::find(all.begin(), all.end(), w.id) == all.end() && foot_beside(w, all)) fit_way(w, true); // a sidewalk goes up and down with the roads it leads over
    for (const int id : all) if (const Way* const w = way(id)) roof_land(*w), face_land(*w);
}
uint64_t walks_at(const Node& n) // beside which parts of a roundabout a sidewalk lies: from one road to the next, where both have one there, as lay_ring_walks lays them (walks.inl)
{
    struct Arm { float turn; bool left, right; }; std::vector<Arm> a; for (const Way& w : g_roads.ways) for (const bool end : {false, true}) if ((end ? w.to : w.from) == n.id && w.p.size() > 1) { const float* const p = (end ? w.p.back() : w.p.front()).at; const bool deck = kind_at(w, end ? 1.f : 0.f) != 0; a.push_back({std::atan2(p[1] - n.at[1], p[0] - n.at[0]), !deck && walk_on(w.look, !end), !deck && walk_on(w.look, end)}); }
    if (std::none_of(a.begin(), a.end(), [](const Arm& q) { return q.left || q.right; })) return 0; std::sort(a.begin(), a.end(), [](const Arm& p, const Arm& q) { return p.turn < q.turn; });
    uint64_t o = 0; for (int k = 0; k < 64; ++k) { const float f = (static_cast<float>(k) + .5f) * kHalfTurn / 32 - kHalfTurn; size_t i = a.size() - 1; for (size_t j = 0; j < a.size(); ++j) if (a[j].turn <= f) i = j; if (a[i].left && a[(i + 1) % a.size()].right) o |= 1ull << k; } return o;
}
Bed ring_bed(const Node& n) // the land under a roundabout or a turning circle
{
    Bed b{n.at[0], n.at[1], n.at[2], pad_half(n) + 2}; float out = 0; bool all = true; for (const Way& w : g_roads.ways) if (w.from == n.id || w.to == n.id) out = std::max(out, walk_out(w.look)), all &= w.look.walks == 3; if (n.ring && out > 0) b.round = walks_at(n), all = b.round != 0; if (all && out > 0) b.up[0] = b.up[1] = b.half - 2 - out; return b; // a sidewalk goes all the way round
}
void fit_ring(const Node& n) { Run r; r.b.push_back(ring_bed(n)); r.bank = 14; fit_land(r, 0, n.id); }

// ---- plan.json: a small reader for any JSON, and the writer ----
struct J { char k = 'n'; double n = 0; std::string s; std::vector<J> a; std::vector<std::pair<std::string, J>> o; const J& operator[](const char* q) const { static const J none; for (const auto& [x, v] : o) if (x == q) return v; return none; } float f(float d = 0) const { return k == '0' ? static_cast<float>(n) : d; } int i(int d = 0) const { return k == '0' ? static_cast<int>(n) : d; } };
struct Reader {
    const std::string& t; size_t p = 0; bool bad = false; int deep = 0;
    void space() { while (p < t.size() && (t[p] == ' ' || t[p] == '\n' || t[p] == '\r' || t[p] == '\t')) ++p; }
    J read()
    {
        J v; space(); if (p >= t.size() || deep > 60) { bad = true; return v; } const char c = t[p];
        if (c == '{' || c == '[') { ++p; ++deep; v.k = c; space(); if (p < t.size() && t[p] == (c == '{' ? '}' : ']')) { ++p; --deep; return v; }
            for (;;) { std::string name; if (c == '{') { const J q = read(); space(); if (q.k != '"' || p >= t.size() || t[p] != ':') { bad = true; return v; } ++p; name = q.s; } J e = read(); if (bad) return v; if (c == '{') v.o.emplace_back(std::move(name), std::move(e)); else v.a.push_back(std::move(e)); space(); if (p >= t.size()) { bad = true; return v; } if (t[p] == ',') { ++p; continue; } if (t[p] == (c == '{' ? '}' : ']')) { ++p; --deep; return v; } bad = true; return v; } }
        if (c == '"') { v.k = '"'; for (++p; p < t.size() && t[p] != '"'; ++p) { if (t[p] == '\\' && p + 1 < t.size()) { ++p; if (t[p] == 'u') { bad = p + 4 >= t.size(); if (bad) return v; v.s += static_cast<char>(std::strtol(t.substr(p + 1, 4).c_str(), nullptr, 16) & 0x7F); p += 4; } else v.s += t[p] == 'n' ? '\n' : t[p] == 't' ? '\t' : t[p]; } else v.s += t[p]; } if (p >= t.size()) bad = true; else ++p; return v; }
        if (t.compare(p, 4, "true") == 0) { v.k = 't'; p += 4; return v; } if (t.compare(p, 5, "false") == 0) { v.k = 'f'; p += 5; return v; } if (t.compare(p, 4, "null") == 0) { p += 4; return v; }
        char* e = nullptr; v.n = std::strtod(t.c_str() + p, &e); const size_t q = static_cast<size_t>(e - t.c_str()); if (q == p || !std::isfinite(v.n)) { bad = true; return v; } v.k = '0'; p = q; return v;
    }
};
std::string quoted(const std::string& s) { std::string o = "\""; for (const char c : s) { if (c == '"' || c == '\\') o += '\\'; if (static_cast<unsigned char>(c) >= 32) o += c; } return o + "\""; }
std::string three(const float* v) { char t[80]; std::snprintf(t, sizeof t, "[%.3f, %.3f, %.3f]", v[0], v[1], v[2]); return t; }
std::string risen_text(const Bend& b); void risen_read(const J& j, Bend& b); namespace rise { void follow(const std::vector<int>& ids); } // rise.inl
std::string roads_text()
{
    std::string o = "{\n    \"removed\": ["; char t[300]; for (size_t i = 0; i < g_roads.removed.size(); ++i) o += (i ? ", " : "") + std::to_string(g_roads.removed[i]); o += "],\n    \"nodes\": [";
    for (size_t i = 0; i < g_roads.nodes.size(); ++i) { const Node& n = g_roads.nodes[i]; const int k = all_arms(n); std::snprintf(t, sizeof t, "%s\n      {\"id\": %d, \"at\": %s, \"kind\": \"%s\"", i ? "," : "", n.id, three(n.at).c_str(), n.ring ? "roundabout" : n.turn > 0 ? "turning circle" : k < 2 ? "end" : k == 2 ? "join" : "junction"); o += t; if (n.ring) { std::snprintf(t, sizeof t, ", \"radius\": %.1f, \"lanes\": %d", n.radius, n.lanes); o += t; if (n.dam != 0) { std::snprintf(t, sizeof t, ", \"raised\": %.3f", n.dam); o += t; } } if (n.turn > 0 && !n.ring) { std::snprintf(t, sizeof t, ", \"radius\": %.1f", n.turn); o += t; if (n.dam != 0) { std::snprintf(t, sizeof t, ", \"raised\": %.3f", n.dam); o += t; } } if (n.ring && n.surface > 0) o += ", \"surface\": " + quoted(kSurface[std::clamp(n.surface, 0, Surfaces - 1)].key); if (n.old >= 0) { std::snprintf(t, sizeof t, ", \"old\": %d", n.old); o += t; } o += "}"; }
    o += "],\n    \"ways\": [";
    for (size_t i = 0; i < g_roads.ways.size(); ++i) {
        const Way& w = g_roads.ways[i]; std::snprintf(t, sizeof t, "%s\n      {\"id\": %d, ", i ? "," : "", w.id); o += t; o += "\"name\": " + quoted(w.name) + ", \"style\": " + quoted(w.style) + ", \"replaces\": ["; for (size_t k = 0; k < w.replaces.size(); ++k) o += (k ? ", " : "") + std::to_string(w.replaces[k]);
        std::snprintf(t, sizeof t, "], \"from\": %d, \"to\": %d, \"oneway\": %s, \"traffic\": %s,%s\n       \"points\": [", w.from, w.to, w.look.back ? "false" : "true", w.look.traffic ? "true" : "false", w.look.sits == OnGround ? " \"sits\": \"ground\"," : w.look.sits == AsBridge ? " \"sits\": \"bridge\"," : w.look.sits == Through ? " \"sits\": \"tunnel\"," : ""); if (w.look.round || w.look.walk || w.look.tall != kTube) { std::string u = t; char high[40] = ""; if (w.look.tall != kTube) std::snprintf(high, sizeof high, " \"tunnel_height\": %.1f,", w.look.tall); u.insert(u.find("\n"), std::string(w.look.round ? " \"tunnel\": \"round\"," : "") + (w.look.walk ? " \"tunnel_walk\": true," : "") + high); o += u; } else o += t; if (w.look.lamps != 1) o.insert(o.rfind("\n"), std::string(" \"tunnel_lights\": \"") + kLampKey[std::clamp(w.look.lamps, 0, 3)] + "\","); if (w.told) o.insert(o.rfind("\n"), " \"remembered\": true,"); if (w.look.pier) o.insert(o.rfind("\n"), std::string(" \"pillars\": \"") + kPier[std::clamp(w.look.pier, 0, 2)] + "\","); if (w.look.walks & 3) { char wide_[80]; std::snprintf(wide_, sizeof wide_, " \"sidewalks\": \"%s\", \"sidewalk_width\": %.2f,", kWalkSide[(w.look.walks & 3) - 1], w.look.walk_wide); o.insert(o.rfind("\n"), wide_); } if (w.look.stout != 1) { char size[40]; std::snprintf(size, sizeof size, " \"pillar_size\": %.2f,", w.look.stout); o.insert(o.rfind("\n"), size); } if (w.look.apart != kPierGap) o.insert(o.rfind("\n"), " \"pillar_spacing\": " + std::to_string(std::lround(w.look.apart)) + ",");
        for (size_t k = 0; k < w.p.size(); ++k) o += std::string(k ? ", " : "") + "{\"at\": " + three(w.p[k].at) + ", \"in\": " + three(w.p[k].in) + ", \"out\": " + three(w.p[k].out) + (w.p[k].straight ? ", \"straight\": true" : "") + (w.p[k].cut ? ", \"cut\": " + std::to_string(w.p[k].cut) : "") + risen_text(w.p[k]) + "}"; o += "],\n       \"parts\": [";
        for (size_t k = 0; k < w.parts.size(); ++k) { std::snprintf(t, sizeof t, "%s{\"until\": %.5f, \"kind\": \"%s\", \"lanes\": [%d, %d], \"lane\": %.2f, \"mid\": %.2f, \"shoulder\": %.2f, \"surface\": \"%s\"}", k ? ", " : "", w.parts[k].until, kKind[w.parts[k].kind], w.look.there, w.look.back, w.look.lane, w.look.mid, w.look.shoulder, kSurface[std::clamp(w.look.surface, 0, Surfaces - 1)].key); o += t; } o += "]}";
    }
    return o + "]\n  }";
}
bool read_roads(const J& r)
{
    Roads g; const auto xyz = [](const J& j, float* o) { if (j.a.size() != 3) return false; for (size_t i = 0; i < 3; ++i) o[i] = j.a[i].f(); return true; };
    for (const J& j : r["removed"].a) g.removed.push_back(j.i());
    for (const J& j : r["nodes"].a) { Node n; n.id = j["id"].i(); if (n.id <= 0 || !xyz(j["at"], n.at)) return false; n.ring = j["kind"].s == "roundabout"; n.turn = j["kind"].s == "turning circle" ? std::clamp(j["radius"].f(kTurnUsual), kTurnLeast, kTurnMost) : 0; n.radius = std::clamp(j["radius"].f(22), 8.f, 120.f); n.lanes = std::clamp(j["lanes"].i(1), 1, 4); if (n.ring) for (int i = 0; i < Surfaces; ++i) if (j["surface"].s == kSurface[i].key) n.surface = i; n.old = j["old"].i(-1); n.dam = pad(n) ? j["raised"].f() : 0; g.next = std::max(g.next, n.id + 1); g.nodes.push_back(n); }
    for (const J& j : r["ways"].a) {
        Way w; w.id = j["id"].i(); w.name = j["name"].s; w.style = j["style"].s; w.look.foot = w.style == kFootStyle; w.told = j["remembered"].k == 't'; w.from = j["from"].i(); w.to = j["to"].i(); w.look.traffic = j["traffic"].k != 'f'; w.look.sits = j["sits"].s == "ground" ? OnGround : j["sits"].s == "bridge" ? AsBridge : j["sits"].s == "tunnel" ? Through : ByHeight; if (const float high = j["tunnel_height"].f(); high > kTube && high <= kTallest) w.look.tall = std::round(high * 2) / 2; w.look.round = j["tunnel"].s == "round"; w.look.walk = j["tunnel_walk"].k == 't'; for (int i = 0; i < 4; ++i) if (j["tunnel_lights"].s == kLampKey[i]) w.look.lamps = i; w.look.pier = j["pillars"].s == kPier[1] ? 1 : j["pillars"].s == kPier[2] ? 2 : 0; for (int i = 0; i < 3; ++i) if (j["sidewalks"].s == kWalkSide[i]) w.look.walks = i + 1; if (const float wide_ = j["sidewalk_width"].f(); wide_ > 0) w.look.walk_wide = std::clamp(wide_, kWalkLeast, kWalkMost); if (const float size = j["pillar_size"].f(); size > 0) w.look.stout = stout_of(size); if (const float far_ = j["pillar_spacing"].f(); far_ > 0) w.look.apart = apart_of(far_); for (const J& k : j["replaces"].a) w.replaces.push_back(k.i());
        for (const J& k : j["points"].a) { Bend b; if (!xyz(k["at"], b.at) || !xyz(k["in"], b.in) || !xyz(k["out"], b.out)) return false; b.straight = k["straight"].k == 't'; b.cut = k["cut"].i(); risen_read(k, b); w.p.push_back(b); }
        for (const J& k : j["parts"].a) { const std::string& q = k["kind"].s; w.parts.push_back({k["until"].f(1), q == "bridge" ? 1 : q == "tunnel" ? 2 : 0}); if (k["lanes"].a.size() == 2) { w.look.there = std::clamp(k["lanes"].a[0].i(1), 0, 6); w.look.back = std::clamp(k["lanes"].a[1].i(1), 0, 6); } w.look.lane = k["lane"].f(3.5f); w.look.mid = k["mid"].f(); w.look.shoulder = k["shoulder"].f(1); for (int i = 0; i < Surfaces; ++i) if (k["surface"].s == kSurface[i].key) w.look.surface = i; }
        const auto has = [&](int id) { return std::any_of(g.nodes.begin(), g.nodes.end(), [&](const Node& n) { return n.id == id; }); }; if (w.id <= 0 || w.p.size() < 2 || w.parts.empty() || !has(w.from) || !has(w.to)) return false; g.next = std::max(g.next, w.id + 1); g.ways.push_back(std::move(w));
    }
    g_roads = std::move(g); return true;
}
bool read_guides(const std::wstring& path) // lines: index width x y z x y z ...
{
    std::string t; if (path.empty() || !read_all(path, t)) return false; const char* p = t.c_str(); const char* const end = p + t.size();
    while (p < end) { const char* e = static_cast<const char*>(std::memchr(p, '\n', static_cast<size_t>(end - p))); if (!e) e = end; Guide g{}; char* q = nullptr; g.index = static_cast<int>(std::strtol(p, &q, 10)); g.width = std::strtof(q, &q); while (q < e) { std::array<float, 3> v{}; char* s = q; int k = 0; for (; k < 3; ++k) { v[static_cast<size_t>(k)] = std::strtof(s, &q); if (q == s || q > e) break; s = q; } if (k < 3) break; g.p.push_back(v); } if (g.p.size() > 1) g_guides.push_back(std::move(g)); p = e + 1; }
    return true;
}
