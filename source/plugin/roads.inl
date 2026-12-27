// roads.inl: the roads one draws: points, bends, heights, junctions, roundabouts; the ground that fits itself to them; reading and writing plan.json. No drawing on the screen here.

struct Bend { float at[3]{}, in[3]{}, out[3]{}; bool straight = false; }; // a point of a road and its two handles, relative to it; straight: the road runs in straight lines to it and from it
struct Stretch { float until; int kind; };                   // up to this share of the length: 0 on the ground, 1 bridge, 2 tunnel
constexpr const char* kKind[] = {"ground", "bridge", "tunnel"};
struct Look { int there = 1, back = 1; float lane = 3.5f, mid = 0, shoulder = 1; int surface = 0; bool traffic = true; int sits = 0; float width() const { return static_cast<float>(there + back) * lane + mid + 2 * shoulder; } }; // sits: 0 by its height (plans from before there was a choice), 1 on the ground: the land comes along, 2 a bridge: the land stays
enum Sits { ByHeight, OnGround, AsBridge };
struct Surface { const char* name; const char* key; float r, g, b; }; constexpr Surface kSurface[] = {{"Asphalt", "asphalt", .13f, .14f, .16f}, {"Worn", "worn asphalt", .25f, .25f, .25f}, {"Concrete", "concrete", .52f, .51f, .48f}, {"Gravel", "gravel", .47f, .42f, .35f}, {"Dirt", "dirt", .43f, .30f, .19f}, {"Brick", "brick", .52f, .27f, .21f}}; constexpr int Surfaces = 6;
struct Node { int id = 0; float at[3]{}; bool ring = false; float radius = 22; int lanes = 1; int old = -1; }; // old: the old road (its index) that is met here
struct Way { int id = 0; std::string name, style; std::vector<int> replaces; int from = 0, to = 0; std::vector<Bend> p; std::vector<Stretch> parts; Look look; };
struct Roads { std::vector<Node> nodes; std::vector<Way> ways; std::vector<int> removed; int next = 1; } g_roads;
struct Guide { int index; float width; std::vector<std::array<float, 3>> p; }; std::vector<Guide> g_guides; // the old plan, only to look at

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
    for (size_t i = 0; i < n; ++i) {
        float d[3]; const float l0 = i ? flat(p[i].at, p[i - 1].at) : 0, l1 = i + 1 < n ? flat(p[i].at, p[i + 1].at) : 0;
        if (p[i].straight) { const float up = i && i + 1 < n ? std::clamp((p[i + 1].at[2] - p[i - 1].at[2]) / std::max(1.f, l0 + l1), -.2f, .2f) : 0; for (int k = 0; k < 2; ++k) { p[i].in[k] = i ? (p[i - 1].at[k] - p[i].at[k]) / 3 : 0; p[i].out[k] = i + 1 < n ? (p[i + 1].at[k] - p[i].at[k]) / 3 : 0; } p[i].in[2] = -up * l0 / 3; p[i].out[2] = up * l1 / 3; continue; }
        if (i == 0 && first) { d[0] = first[0]; d[1] = first[1]; } else if (i + 1 == n && last) { d[0] = last[0]; d[1] = last[1]; }
        else if (i == 0 || i + 1 == n) { // an open end continues the bend of its neighbour, so two points make a straight line and three a circle-like arc
            const size_t a = i ? n - 2 : 0; d[0] = p[a + 1].at[0] - p[a].at[0]; d[1] = p[a + 1].at[1] - p[a].at[1];
            if (n > 2) { const size_t q = i ? n - 2 : 1, r = i ? n - 3 : 2; const float lq = std::max(1.f, flat(p[q].at, p[r].at)), la = std::max(1.f, flat(p[a + 1].at, p[a].at)); const float s = i ? 1.f : -1.f, mx = (p[q].at[0] - p[r].at[0]) * s / lq, my = (p[q].at[1] - p[r].at[1]) * s / lq, ux = d[0] / la, uy = d[1] / la, w = std::min(1.f, lq / la) * .5f; d[0] = ux + (ux - mx) * w; d[1] = uy + (uy - my) * w; }
        }
        else { const float a = 1 / std::max(1.f, l0), b = 1 / std::max(1.f, l1); d[0] = (p[i].at[0] - p[i - 1].at[0]) * a * a + (p[i + 1].at[0] - p[i].at[0]) * b * b; d[1] = (p[i].at[1] - p[i - 1].at[1]) * a * a + (p[i + 1].at[1] - p[i].at[1]) * b * b; }
        const float l = std::max(1e-5f, std::hypot(d[0], d[1])); d[0] /= l; d[1] /= l;
        const float up = i && i + 1 < n ? std::clamp((p[i + 1].at[2] - p[i - 1].at[2]) / std::max(1.f, l0 + l1), -.2f, .2f) : 0; // ends lie level: junctions stay flat
        for (int k = 0; k < 2; ++k) { p[i].in[k] = -d[k] * l0 / 3; p[i].out[k] = d[k] * l1 / 3; } p[i].in[2] = -up * l0 / 3; p[i].out[2] = up * l1 / 3;
    }
}
// where a road touches the land, where it needs a bridge or a tunnel; stretches shorter than 12 m join their neighbour
void find_parts(Way& w)
{
    const std::vector<Dot> d = dots(w.p, 4); w.parts.clear(); if (d.size() < 2) { w.parts.push_back({1, 0}); return; }
    struct R { float a, b; int k; }; std::vector<R> r; const float len = std::max(.1f, d.back().s);
    for (size_t i = 0; i + 1 < d.size(); ++i) { const float up = d[i].at[2] - height(d[i].at[0], d[i].at[1]); const bool sea = height(d[i].at[0], d[i].at[1]) < .3f; const int k = sea && up > .5f ? 1 : w.look.sits == OnGround ? 0 : up > (w.look.sits == AsBridge ? 1.f : 4.f) ? 1 : up < -5 ? 2 : 0; if (!r.empty() && r.back().k == k) r.back().b = d[i + 1].s; else r.push_back({d[i].s, d[i + 1].s, k}); }
    for (bool more = true; more && r.size() > 1;) { more = false; for (size_t i = 0; i < r.size(); ++i) if (r[i].b - r[i].a < 12) { r[i].k = i ? r[i - 1].k : r[i + 1].k; std::vector<R> q; for (const R& e : r) { if (!q.empty() && q.back().k == e.k) q.back().b = e.b; else q.push_back(e); } r = q; more = true; break; } }
    for (const R& e : r) w.parts.push_back({e.b / len, e.k}); w.parts.back().until = 1;
}
int kind_at(const Way& w, float share) { for (const Stretch& s : w.parts) if (share <= s.until) return s.kind; return 0; }
float steepest(const std::vector<Bend>& p) { float m = 0; const std::vector<Dot> d = dots(p, 8); for (size_t i = 1; i < d.size(); ++i) m = std::max(m, std::fabs(d[i].at[2] - d[i - 1].at[2]) / std::max(.5f, d[i].s - d[i - 1].s)); return m; }

// ---- finding what the mouse is near ----
struct Near { int node = 0, way = 0, point = -1; float share = 0, at[3]{}, d = 9e9f; int seg = 0; float t = 0; int old = -1; bool any() const { return node || way || old >= 0; } };
Near near_road(float x, float y, float reach, int without = 0, bool ends = true) // without: a point that is being dragged, and its roads; ends: may it be the end of a road
{
    Near b; const float q[2] = {x, y};
    for (const Node& n : g_roads.nodes) { if (n.id == without || !ends) continue; const float d = n.ring ? std::fabs(flat(n.at, q) - n.radius) : flat(n.at, q); if (d < reach && d < b.d) { b = {}; b.node = n.id; b.d = d; std::memcpy(b.at, n.at, 12); } }
    if (b.node) return b; // ends and junctions come first
    for (const Way& w : g_roads.ways) {
        if (without && (w.from == without || w.to == without)) continue; bool close = false; for (size_t i = 0; i + 1 < w.p.size() && !close; ++i) { const float r = flat(w.p[i].at, w.p[i + 1].at) + reach + 20; close = flat(w.p[i].at, q) < r; } if (!close) continue;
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
        for (int i = 0; i < 3; ++i) z.p.front().in[i] = w->p.back().out[i] = 0; find_parts(*w); find_parts(z); g_roads.ways.push_back(std::move(z)); return n;
    }
    const Bend a = w->p[static_cast<size_t>(seg)], b = w->p[static_cast<size_t>(seg) + 1]; Bend m, a2 = a, b2 = b;
    for (int i = 0; i < 3; ++i) { const float p0 = a.at[i], p1 = p0 + a.out[i], p3 = b.at[i], p2 = p3 + b.in[i], q0 = p0 + (p1 - p0) * t, q1 = p1 + (p2 - p1) * t, q2 = p2 + (p3 - p2) * t, r0 = q0 + (q1 - q0) * t, r1 = q1 + (q2 - q1) * t, c = r0 + (r1 - r0) * t; m.at[i] = c; m.in[i] = r0 - c; m.out[i] = r1 - c; a2.out[i] = q0 - p0; b2.in[i] = q2 - p3; }
    m.straight = a.straight && b.straight; const int n = add_node(m.at); w = way(id); Way z = *w; z.id = g_roads.next++; z.from = n; z.p.assign(w->p.begin() + seg + 1, w->p.end()); z.p[0] = b2; z.p.insert(z.p.begin(), m); z.p[0].in[0] = z.p[0].in[1] = z.p[0].in[2] = 0;
    w->p.resize(static_cast<size_t>(seg) + 1); w->p.back() = a2; w->p.push_back(m); w->p.back().out[0] = w->p.back().out[1] = w->p.back().out[2] = 0; w->to = n; find_parts(*w); find_parts(z); g_roads.ways.push_back(std::move(z)); return n;
}
// the direction a new road should start with at a node: straight on from a single road, softly out of one it leaves at a small angle; false = free
bool start_way(int id, const float* toward, float* o, int without = 0)
{
    const Node* n = node(id); if (!n || n->ring) return false; float best = std::cos(38 * 3.14159265f / 180); bool found = false; float d[2] = {toward[0] - n->at[0], toward[1] - n->at[1]}; const float l = std::max(1e-3f, std::hypot(d[0], d[1])); d[0] /= l; d[1] /= l; int count = 0; float only[2]{};
    for (const Way& w : g_roads.ways) for (int e = 0; e < 2; ++e) {
        if (w.id == without || (e ? w.to : w.from) != id) continue; const Bend& b = e ? w.p.back() : w.p.front(); const float* h = e ? b.in : b.out; const float m = std::max(1e-4f, std::hypot(h[0], h[1])); const float out[2] = {h[0] / m, h[1] / m}; ++count; only[0] = -out[0]; only[1] = -out[1];
        for (const float s : {1.f, -1.f}) { const float c = (d[0] * out[0] + d[1] * out[1]) * s; if (c > best) { best = c; o[0] = out[0] * s; o[1] = out[1] * s; found = true; } } }
    if (count == 1 && d[0] * only[0] + d[1] * only[1] > .2f) { o[0] = only[0]; o[1] = only[1]; return true; }
    return found;
}
void onto_ring(const Node& n, const float* from, float* at_) { const float l = std::max(1e-3f, flat(from, n.at)); at_[0] = n.at[0] + (from[0] - n.at[0]) / l * n.radius; at_[1] = n.at[1] + (from[1] - n.at[1]) / l * n.radius; at_[2] = n.at[2]; }
// a road laid over hills goes up and down with them: where it would be more than 2 m off the land, it gets a point more there. Not for stretches that were meant to be high or deep
void follow_land(std::vector<Bend>& p, const float* first, const float* last)
{
    const auto off = [](const float* a) { return a[2] - std::max(0.f, height(a[0], a[1])) - .2f; };
    for (int round = 0; round < 24; ++round) {
        float worst = 2; int seg = -1; float t = 0;
        for (size_t i = 0; i + 1 < p.size(); ++i) {
            if (std::fabs(off(p[i].at)) > 1.2f || std::fabs(off(p[i + 1].at)) > 1.2f) continue; const float len = flat(p[i].at, p[i + 1].at); if (len < 50) continue;
            const int n = static_cast<int>(len / 6) + 1; for (int k = 1; k < n; ++k) { const float u = static_cast<float>(k) / static_cast<float>(n); if (u * len < 22 || (1 - u) * len < 22) continue; float a[3]; curve(p[i], p[i + 1], u, a); if (height(a[0], a[1]) < .3f) continue; const float m = std::fabs(off(a)); if (m > worst) { worst = m; seg = static_cast<int>(i); t = u; } } // over water it stays level: a bridge
        }
        if (seg < 0) return; Bend b; curve(p[static_cast<size_t>(seg)], p[static_cast<size_t>(seg) + 1], t, b.at); b.at[2] = height(b.at[0], b.at[1]) + .2f; b.straight = p[static_cast<size_t>(seg)].straight && p[static_cast<size_t>(seg) + 1].straight; p.insert(p.begin() + seg + 1, b); soften(p, first, last);
    }
}
void settle(Way& w, bool fresh = false) // after its ends have moved: ends on their nodes, handles smooth again
{
    const Node *a = node(w.from), *b = node(w.to); if (!a || !b || w.p.size() < 2) return;
    // bends that lie inside of a roundabout go: the road would run back into its middle
    if (a->ring) while (w.p.size() > 2 && flat(w.p[1].at, a->at) < a->radius + 6) w.p.erase(w.p.begin() + 1);
    if (b->ring) while (w.p.size() > 2 && flat(w.p[w.p.size() - 2].at, b->at) < b->radius + 6) w.p.erase(w.p.end() - 2);
    if (a->ring) onto_ring(*a, w.p[1].at, w.p.front().at); else std::memcpy(w.p.front().at, a->at, 12);
    if (b->ring) onto_ring(*b, w.p[w.p.size() - 2].at, w.p.back().at); else std::memcpy(w.p.back().at, b->at, 12);
    float f[2], l[2]; const bool hf = start_way(w.from, w.p[1].at, f, w.id), hl = start_way(w.to, w.p[w.p.size() - 2].at, l, w.id); if (hl) { l[0] = -l[0]; l[1] = -l[1]; } soften(w.p, hf ? f : nullptr, hl ? l : nullptr); if (fresh) follow_land(w.p, hf ? f : nullptr, hl ? l : nullptr); find_parts(w);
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
struct Bed { float x, y, z, half, more = 0; }; // more: a wider bank here, for a road that lies high over the land or deep in it
float road_cut(const Way& w, bool end); float ring_half(const Node& n) { return static_cast<float>(n.lanes) * 2; } // half as wide as the lane that goes round
struct Level { float cut[2]{}, z[2]{}; bool there = false; }; // at a junction all roads lie at one height, and run softly on to their own from there
Level level_of(const Way& w) { Level l; for (int e = 0; e < 2; ++e) { const Node* const n = node(e ? w.to : w.from); const float c = road_cut(w, e == 1); if (!n || n->ring || c <= 0) continue; l.cut[e] = c; l.z[e] = n->at[2]; l.there = true; } return l; }
float level_z(const Level& l, float s, float len, float z) { if (l.there) for (int e = 0; e < 2; ++e) if (l.cut[e] > 0) { const float away = e ? len - s : s, k = away <= l.cut[e] ? 1.f : 1 - ease((away - l.cut[e]) / 16); z += (l.z[e] - z) * k; } return z; }
std::vector<std::array<Bed, 2>> other_beds(int way, int ring, float x0, float y0, float x1, float y1) // the beds of all other roads and roundabouts that reach into this square
{
    std::vector<std::array<Bed, 2>> o; const auto add = [&](const Bed& a, const Bed& b) { const float r = std::max(a.half, b.half) + 6; if (std::max(a.x, b.x) + r > x0 && std::min(a.x, b.x) - r < x1 && std::max(a.y, b.y) + r > y0 && std::min(a.y, b.y) - r < y1) o.push_back({a, b}); };
    for (const Node& n : g_roads.nodes) if (n.ring && n.id != ring) { const Bed b{n.at[0], n.at[1], n.at[2], n.radius + static_cast<float>(n.lanes) * 2.2f}; add(b, b); }
    for (const Way& w : g_roads.ways) if (w.id != way) { const std::vector<Dot> d = dots(w.p, 4); if (d.empty()) continue; const float len = std::max(.1f, d.back().s), h = w.look.width() / 2 + .6f; const Level lv = level_of(w); const auto z_ = [&](const Dot& e) { return level_z(lv, e.s, len, e.at[2]); }; for (size_t i = 1; i < d.size(); ++i) if (kind_at(w, d[i - 1].s / len) == 0 && kind_at(w, d[i].s / len) == 0) add({d[i - 1].at[0], d[i - 1].at[1], z_(d[i - 1]), h}, {d[i].at[0], d[i].at[1], z_(d[i]), h}); }
    return o;
}
void fit_land(const std::vector<Bed>& all, float bank_, int way = 0, int ring = 0) // under the road the land is the road's height (a hand lower), then a soft bank. Another road's bed stays as it is: the bank fades out before it, and where two beds meet the lower one counts
{
    if (all.empty()) return; const int keep = g_set.steep; g_set.steep = 0; float w0 = 9e9f, s0 = 9e9f, e0 = -9e9f, n0 = -9e9f; for (const Bed& b : all) { const float r = b.half + bank_ + b.more; w0 = std::min(w0, b.x - r); s0 = std::min(s0, b.y - r); e0 = std::max(e0, b.x + r); n0 = std::max(n0, b.y + r); } const std::vector<std::array<Bed, 2>> round_ = other_beds(way, ring, w0, s0, e0, n0);
    for (size_t a = 0; a + 1 < all.size() || a == 0; a += 12) { // piece by piece, so that a long road stays quick; every metre belongs to the piece it is nearest to
        const size_t e = std::min(all.size(), a + 13), from = a > 10 ? a - 10 : 0, to = std::min(all.size(), e + 10); float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; for (size_t i = a; i < e; ++i) { const float r = all[i].half + bank_ + all[i].more; x0 = std::min(x0, all[i].x - r); y0 = std::min(y0, all[i].y - r); x1 = std::max(x1, all[i].x + r); y1 = std::max(y1, all[i].y + r); }
        std::vector<std::array<Bed, 2>> others; for (const auto& q : round_) { const float r = std::max(q[0].half, q[1].half) + 6; if (std::max(q[0].x, q[1].x) + r > x0 && std::min(q[0].x, q[1].x) - r < x1 && std::max(q[0].y, q[1].y) + r > y0 && std::min(q[0].y, q[1].y) - r < y1) others.push_back(q); }
        over(x0, y0, x1, y1, [&](int i, int j, float z, const float*, int) -> float {
            const float x = static_cast<float>(i), y = static_cast<float>(j); float best = 9e9f, want = 0, half = 0, bank = bank_; size_t nearest = a;
            for (size_t k = from; k + 1 < to; ++k) { const Bed &p = all[k], &q = all[k + 1]; const float dx = q.x - p.x, dy = q.y - p.y, t = std::clamp(((x - p.x) * dx + (y - p.y) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f), d = std::hypot(x - p.x - dx * t, y - p.y - dy * t); if (d < best) { best = d; nearest = k; want = p.z + (q.z - p.z) * t - .12f; half = p.half; bank = bank_ + p.more + (q.more - p.more) * t; } }
            if (nearest < a || nearest >= a + 12) return 0; if (all.size() < 2) { best = std::hypot(x - all[a].x, y - all[a].y); want = all[a].z - .12f; half = all[a].half; bank = bank_ + all[a].more; }
            if (best >= half + bank) return 0; float out_ = 9e9f, low = 9e9f; for (const auto& [p, q] : others) { const float dx = q.x - p.x, dy = q.y - p.y, t = std::clamp(((x - p.x) * dx + (y - p.y) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f), d = std::hypot(x - p.x - dx * t, y - p.y - dy * t) - p.half; out_ = std::min(out_, d); if (d <= 0) low = std::min(low, p.z + (q.z - p.z) * t - .12f); }
            if (best <= half) return std::min(want, low) - z; if (out_ <= 0) return std::min(0.f, low - z); return (want - z) * ease(1 - (best - half) / bank) * (out_ < 6 ? ease(out_ / 6) : 1.f); });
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
    *half = l.width() / 2; *mid = l.mid; const float whole = *half; const auto near_ = [&](const Taper& t, float away) { if (away >= t.len) return; const float k = 1 - ease(away / t.len); *half -= (whole - t.half) * k; *mid += (std::min(t.mid, l.mid) - l.mid) * k; }; near_(a, s); near_(b, road - s);
}
void fit_way(const Way& w) // as wide as the road is at most: so the land still fits when the road beside it is changed later
{
    if (w.look.sits == AsBridge) return; const std::vector<Dot> d = dots(w.p, 5); if (d.size() < 2) return; std::vector<Bed> b; const float len = d.back().s; const Level lv = level_of(w);
    for (const Dot& e : d) { if (kind_at(w, e.s / len) == 0) b.push_back({e.at[0], e.at[1], level_z(lv, e.s, len, e.at[2]), w.look.width() / 2 + 1.5f, w.look.sits == OnGround ? std::clamp(std::fabs(e.at[2] - height(e.at[0], e.at[1])) * 2 - 6, 0.f, 90.f) : 0}); else { fit_land(b, 12, w.id); b.clear(); } } fit_land(b, 12, w.id);
}
void fit_ways(const std::vector<int>& ids) // these roads, and those that meet them: a new junction lifts or lowers their ends too
{
    std::vector<int> all = ids; for (const int id : ids) for (const Way& w : g_roads.ways) if (w.id == id) for (const Way& o : g_roads.ways) if ((o.from == w.from || o.to == w.from || o.from == w.to || o.to == w.to) && std::find(all.begin(), all.end(), o.id) == all.end()) all.push_back(o.id);
    for (const int id : all) for (const Way& w : g_roads.ways) if (w.id == id) fit_way(w);
}
void fit_ring(const Node& n) { std::vector<Bed> b{{n.at[0], n.at[1], n.at[2], n.radius + static_cast<float>(n.lanes) * 2.2f + 2}}; fit_land(b, 14, 0, n.id); }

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
std::string roads_text()
{
    std::string o = "{\n    \"removed\": ["; char t[300]; for (size_t i = 0; i < g_roads.removed.size(); ++i) o += (i ? ", " : "") + std::to_string(g_roads.removed[i]); o += "],\n    \"nodes\": [";
    for (size_t i = 0; i < g_roads.nodes.size(); ++i) { const Node& n = g_roads.nodes[i]; const int k = all_arms(n); std::snprintf(t, sizeof t, "%s\n      {\"id\": %d, \"at\": %s, \"kind\": \"%s\"", i ? "," : "", n.id, three(n.at).c_str(), n.ring ? "roundabout" : k < 2 ? "end" : k == 2 ? "join" : "junction"); o += t; if (n.ring) { std::snprintf(t, sizeof t, ", \"radius\": %.1f, \"lanes\": %d", n.radius, n.lanes); o += t; } if (n.old >= 0) { std::snprintf(t, sizeof t, ", \"old\": %d", n.old); o += t; } o += "}"; }
    o += "],\n    \"ways\": [";
    for (size_t i = 0; i < g_roads.ways.size(); ++i) {
        const Way& w = g_roads.ways[i]; std::snprintf(t, sizeof t, "%s\n      {\"id\": %d, ", i ? "," : "", w.id); o += t; o += "\"name\": " + quoted(w.name) + ", \"style\": " + quoted(w.style) + ", \"replaces\": ["; for (size_t k = 0; k < w.replaces.size(); ++k) o += (k ? ", " : "") + std::to_string(w.replaces[k]);
        std::snprintf(t, sizeof t, "], \"from\": %d, \"to\": %d, \"oneway\": %s, \"traffic\": %s,%s\n       \"points\": [", w.from, w.to, w.look.back ? "false" : "true", w.look.traffic ? "true" : "false", w.look.sits == OnGround ? " \"sits\": \"ground\"," : w.look.sits == AsBridge ? " \"sits\": \"bridge\"," : ""); o += t;
        for (size_t k = 0; k < w.p.size(); ++k) o += std::string(k ? ", " : "") + "{\"at\": " + three(w.p[k].at) + ", \"in\": " + three(w.p[k].in) + ", \"out\": " + three(w.p[k].out) + (w.p[k].straight ? ", \"straight\": true}" : "}"); o += "],\n       \"parts\": [";
        for (size_t k = 0; k < w.parts.size(); ++k) { std::snprintf(t, sizeof t, "%s{\"until\": %.5f, \"kind\": \"%s\", \"lanes\": [%d, %d], \"lane\": %.2f, \"mid\": %.2f, \"shoulder\": %.2f, \"surface\": \"%s\"}", k ? ", " : "", w.parts[k].until, kKind[w.parts[k].kind], w.look.there, w.look.back, w.look.lane, w.look.mid, w.look.shoulder, kSurface[std::clamp(w.look.surface, 0, Surfaces - 1)].key); o += t; } o += "]}";
    }
    return o + "]\n  }";
}
bool read_roads(const J& r)
{
    Roads g; const auto xyz = [](const J& j, float* o) { if (j.a.size() != 3) return false; for (size_t i = 0; i < 3; ++i) o[i] = j.a[i].f(); return true; };
    for (const J& j : r["removed"].a) g.removed.push_back(j.i());
    for (const J& j : r["nodes"].a) { Node n; n.id = j["id"].i(); if (n.id <= 0 || !xyz(j["at"], n.at)) return false; n.ring = j["kind"].s == "roundabout"; n.radius = std::clamp(j["radius"].f(22), 8.f, 120.f); n.lanes = std::clamp(j["lanes"].i(1), 1, 4); n.old = j["old"].i(-1); g.next = std::max(g.next, n.id + 1); g.nodes.push_back(n); }
    for (const J& j : r["ways"].a) {
        Way w; w.id = j["id"].i(); w.name = j["name"].s; w.style = j["style"].s; w.from = j["from"].i(); w.to = j["to"].i(); w.look.traffic = j["traffic"].k != 'f'; w.look.sits = j["sits"].s == "ground" ? OnGround : j["sits"].s == "bridge" ? AsBridge : ByHeight; for (const J& k : j["replaces"].a) w.replaces.push_back(k.i());
        for (const J& k : j["points"].a) { Bend b; if (!xyz(k["at"], b.at) || !xyz(k["in"], b.in) || !xyz(k["out"], b.out)) return false; b.straight = k["straight"].k == 't'; w.p.push_back(b); }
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
