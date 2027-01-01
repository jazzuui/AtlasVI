// rings.inl: where a roundabout may stand, and what a click with that tool means. Part of roads_view.inl
constexpr float kRingApart = 8; // so much land stays between the edges of two roundabouts
float ring_edge(float radius, int lanes) { return radius + static_cast<float>(lanes) * 2 + kRimWide; } // so far from its middle it reaches, with the strip beside it. A turning circle is one without lanes
float pad_edge(const Node& n) { return n.ring ? ring_edge(n.radius, n.lanes) : n.turn + kRimWide; }
int ring_lanes() { return std::clamp(R.look.there, 1, 4); }
int ring_at(const float* a) // the roundabout this place lies on, or inside of
{
    int o = 0; float best = 9e9f; for (const Node& n : g_roads.nodes) if (n.ring && std::fabs(n.at[2] - a[2]) < kLevel) if (const float d = flat(n.at, a); d < ring_edge(n.radius, n.lanes) && d < best) best = d, o = n.id; return o;
}
const char* ring_blocked(const float* at_, float radius, int lanes, int self = 0, int road = 0, const Node* was = nullptr) // why a roundabout can't stand here; nullptr: it can. self: its own point, road: the one it is set on. was: how it stood until now: what was too close already may stay so, but comes no closer
{
    const float edge = ring_edge(radius, lanes); for (const Node& n : g_roads.nodes) if (pad(n) && n.id != self && std::fabs(n.at[2] - at_[2]) < kLevel) { const float room = flat(n.at, at_) - pad_edge(n) - edge; if (room < kRingApart - .01f && !(was && pad(*was) && room >= flat(n.at, was->at) - pad_edge(n) - pad_edge(*was) - .01f)) return n.ring ? "Too close to another roundabout" : "Too close to a turning circle"; }
    const auto on = [](const Way& w, const float* c, float r, int l) { const float in_ = l ? r - static_cast<float>(l) * 2 - .3f : -9e9f, out_ = ring_edge(r, l) + 1, half = w.look.width() / 2 + kRimWide; float near_ = 9e9f, far_ = 0; const std::vector<Dot> d = dots(w.p, 4); for (size_t i = 1; i < d.size(); ++i) { const float *a = d[i - 1].at, *b = d[i].at; if (std::fabs(b[2] - c[2]) >= kLevel) continue; /* it passes above it or below it */ const float dx = b[0] - a[0], dy = b[1] - a[1], t = std::clamp(((c[0] - a[0]) * dx + (c[1] - a[1]) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f); near_ = std::min(near_, std::hypot(a[0] + dx * t - c[0], a[1] + dy * t - c[1])); far_ = std::max({far_, flat(a, c), flat(b, c)}); } return near_ < out_ + half && far_ > in_ - half; };
    for (const Way& w : g_roads.ways) { if (w.look.foot || w.id == road || (self && (w.from == self || w.to == self))) continue; bool close = false; for (size_t i = 0; i + 1 < w.p.size() && !close; ++i) close = std::hypot(w.p[i].at[0] - at_[0], w.p[i].at[1] - at_[1]) < flat(w.p[i].at, w.p[i + 1].at) * 1.5f + edge + w.look.width() + 10; if (close && on(w, at_, radius, lanes) && !(was && pad(*was) && on(w, was->at, was->ring ? was->radius : was->turn, was->ring ? was->lanes : 0))) return "Too close to another road"; } return nullptr; // roads that don't belong to it
}
struct RingSpot { int ring = 0; float at[3]{}; const char* why = nullptr; }; // what a click here would do. ring: the one that is changed; 0: a new one
RingSpot ring_spot(const Near& n)
{
    RingSpot o; if (const Node* const q = node(n.node); q && q->ring) o.ring = q->id; else o.ring = ring_at(E.at); if (o.ring) { const Node& q = *node(o.ring); std::memcpy(o.at, q.at, 12); o.why = ring_blocked(q.at, R.radius, ring_lanes(), q.id, 0, &q); return o; }
    std::memcpy(o.at, n.node || n.way ? n.at : bend_here(E.at).at, 12); o.why = ring_blocked(o.at, R.radius, ring_lanes(), n.node, n.way); return o;
}
bool ring_same(const Node& q) { return std::fabs(q.radius - R.radius) < .05f && q.lanes == ring_lanes() && q.surface == R.look.surface; }
void ring_changed(int id) // its roads end on its edge again, and the land lies right
{
    clear_ring(id); std::vector<int> at_; for (Way& w : g_roads.ways) if (w.from == id || w.to == id) settle(w), at_.push_back(w.id); if (R.fit) { fit_ring(*node(id)); fit_ways(at_); } tidy();
}
bool ring_click(const Near& n) // true: that was all of it. false: a new one may be made here
{
    const RingSpot o = ring_spot(n); if (o.why) { say(o.why, kRed); return true; } if (!o.ring) return false; if (ring_same(*node(o.ring))) { say("This roundabout is like that already", kDim); return true; } // never a second one on the same place
    touch_roads(); Node& q = *node(o.ring); q.radius = R.radius; q.lanes = ring_lanes(); q.surface = std::clamp(R.look.surface, 0, Surfaces - 1); ring_changed(o.ring); end_stroke(); say("Roundabout changed", kAccent); return true;
}
bool ring_pulled(const Node& q, float* to) // a roundabout in the hand stops before the next one, and slides along beside it. false: it can't go there at all
{
    bool held = false; for (int round = 0; round < 6; ++round) { bool moved = false; for (const Node& n : g_roads.nodes) if (pad(n) && n.id != q.id && std::fabs(n.at[2] - to[2]) < kLevel) { const float least = std::min(pad_edge(n) + ring_edge(q.radius, q.lanes) + kRingApart, flat(n.at, q.at)), d = flat(n.at, to); if (d >= least - .005f) continue; const float* const from = d > 1 ? to : q.at; const float l = std::max(.1f, flat(from, n.at)), x = n.at[0] + (from[0] - n.at[0]) / l * least, y = n.at[1] + (from[1] - n.at[1]) / l * least; to[0] = x; to[1] = y; moved = held = true; } if (!moved) break; }
    if (const char* const why = ring_blocked(to, q.radius, q.lanes, q.id, 0, &q)) { say(why, kRed, 1.5); return false; } if (held) { say("Too close to another roundabout", kRed, 1.5); if (R.grab_up >= -1.5f) to[2] = rest_at(to) + R.grab_up; } return true;
}
std::string ring_info() // the line at the bottom of the screen
{
    const RingSpot o = ring_spot(R.near_); if (o.why) return std::string(o.why); if (!o.ring) return "Click a junction, a road or the land"; const Node& q = *node(o.ring); const auto as_ = [](float r, int l, int s) { std::string t = kSurface[std::clamp(s, 0, Surfaces - 1)].name; t[0] = static_cast<char>(std::tolower(t[0])); return length(r * 2) + ", " + std::to_string(l) + (l > 1 ? " lanes, " : " lane, ") + t; };
    return "This roundabout: " + as_(q.radius, q.lanes, q.surface) + (ring_same(q) ? "" : ". Click: " + as_(R.radius, ring_lanes(), R.look.surface));
}
// ---- the turning circle at the end of a street ----
struct TurnSpot { int node = 0, way = 0, seg = 0; float t = 0, at[3]{}; bool have = false; const char* why = nullptr; }; // what a click here would do. have: there is one already. node 0 and way 0: nothing is near
float turn_wide(int id, int way_) { float h = 0; for (const Way& w : g_roads.ways) if (w.id == way_ || (id && (w.from == id || w.to == id))) h = std::max(h, w.look.width() / 2); return std::max(R.turn, h + kTurnMore); } // never narrower than its road
TurnSpot turn_spot(const Near& n)
{
    TurnSpot o; for (const Node& q : g_roads.nodes) if (q.turn > 0 && !q.ring && std::fabs(q.at[2] - E.at[2]) < kLevel && flat(q.at, E.at) < q.turn + 1) o.node = q.id, o.have = true;
    if (!o.node) { if (const Node* const q = node(n.node)) { if (q->ring) { o.why = "There is a roundabout already"; std::memcpy(o.at, q->at, 12); return o; } o.node = q->id; } else if (const Way* const w = way(n.way)) { const float l = long_(*w), s = n.share * l; const int end = s < 15 && s <= l / 2 ? w->from : l - s < 15 ? w->to : 0; if (const Node* const e = node(end); e && !e->ring) o.node = end, o.have = e->turn > 0; /* close to its end: that is what was meant */ else o.way = w->id, o.seg = n.seg, o.t = n.t; } }
    if (const Node* const q = node(o.node)) std::memcpy(o.at, q->at, 12); else if (o.way) std::memcpy(o.at, n.at, 12); else { std::memcpy(o.at, E.at, 12); return o; }
    o.why = ring_blocked(o.at, turn_wide(o.node, o.way), 0, o.node, o.way, node(o.node)); return o;
}
void circle_off(int id) // the street simply ends there again
{
    Node* const q = node(id); if (!q) return; q->turn = 0; q->dam = 0; std::vector<int> ids; for (Way& w : g_roads.ways) if (w.from == id || w.to == id) settle(w), ids.push_back(w.id); rise::follow(ids); if (R.fit) fit_ways(ids);
}
// The one that was made last or clicked last stays in the hand: the slider and the mouse wheel change its size (pick.inl). A click beside it lets go of it, and so does looking away
struct { int id = 0; bool on = false; float was = 0; double at = -1e9; } Circle; // on: its size is changing just now, was: how big it was before that, at: when the wheel was turned last
Node* circle_held() { Node* const q = Circle.id && R.tool == Round && R.circle ? node(Circle.id) : nullptr; return q && q->turn > 0 && !q->ring ? q : nullptr; }
float circle_now() { const Node* const q = circle_held(); return q ? q->turn : R.turn; } // the size that the page shows
void turn_click(const Near& n)
{
    const TurnSpot o = turn_spot(n); if (o.have) { Circle.id = o.node; R.turn = node(o.node)->turn; say("Turning circle, " + length(R.turn * 2) + " across. The slider changes its size", kAccent, 5); return; } if (o.why) { say(o.why, kRed); return; } if (!o.node && !o.way) { if (!circle_held()) say("Click the end of a road", kDim); Circle.id = 0; return; } const float r = turn_wide(o.node, o.way);
    touch_roads(); const int here = o.node ? o.node : split(o.way, o.seg, o.t); Node* const q = node(here); if (!q) { g_stroke_roads.reset(); return; } q->turn = r; std::vector<int> at_; for (Way& w : g_roads.ways) if (w.from == here || w.to == here) settle(w), at_.push_back(w.id);
    bool made = false; for (const Way& w : g_roads.ways) made |= (w.from == here && mouth_at(w, false) > 0) || (w.to == here && mouth_at(w, true) > 0); if (!made) { std::swap(*g_stroke_roads, g_roads); g_stroke_roads.reset(); say("The road is too short for it", kRed); return; } if (R.fit) { rise::follow(at_); fit_ring(*node(here)); fit_ways(at_); } tidy(); end_stroke(); Circle.id = here; R.turn = r; say("A turning circle, " + length(r * 2) + " across. The slider changes its size", kAccent, 5);
}
std::string turn_info() // the line at the bottom of the screen
{
    const TurnSpot o = turn_spot(R.near_); if (o.have) return "This one is " + length(node(o.node)->turn * 2) + " across. " + (circle_held() && Circle.id == o.node ? "The slider and the wheel change its size" : "Click it to change its size"); if (o.why) return o.why; if (!o.node && !o.way) return "Click the end of a road"; const float r = turn_wide(o.node, o.way); return "Click: a turning circle, " + length(r * 2) + " across" + (R.turn < r - .05f ? ", its road is as wide as that" : "");
}
bool edge_of(float* at_) // a sidewalk of its own that begins or ends on a road, or just beside it: at the road's edge, or at the edge of the sidewalk that is there. false: there is no road
{
    const Only only_(1); const Near n = near_road(at_[0], at_[1], 1.5f + kWalkMost, 0, false); const Way* const w = way(n.way); if (!w || kind_at(*w, n.share) != 0) return false; std::vector<Dot> d = dots(w->p, 1); if (d.size() < 2) return false; rounded(*w, d); const Level lv = level_of(*w); const float len = std::max(.1f, d.back().s); size_t i = 0; float best = 9e9f; for (size_t k = 0; k < d.size(); ++k) if (const float f = flat(d[k].at, at_); f < best) best = f, i = k;
    const Dot& e = d[i]; const float side = (at_[0] - e.at[0]) * e.side[0] + (at_[1] - e.at[1]) * e.side[1]; const bool left = side > 0; const float edge = w->look.width() / 2 + (walk_on(w->look, left) ? walk_out(w->look) : 0.f); if (std::fabs(side) > edge + 1.5f) return false; for (int k = 0; k < 2; ++k) at_[k] = e.at[k] + e.side[k] * (left ? edge : -edge); at_[2] = level_z(lv, e.s, len, e.at[2]); return true;
}
// ---- sidewalks: a click beside a street lays one on that side, or on both. A second click takes it away ----
float per_metre(const float* a); // pick.inl
struct WalkAt { int way = 0; bool left = false; int bits = 0; bool away = false; }; // bits: the sides a click means. away: they have one already, just as wide
WalkAt walk_at()
{
    const Only only_(1); WalkAt o; const Near n = near_road(E.at[0], E.at[1], 4 + R.walk_wide, 0, false); const Way* const w = way(n.way); if (!w) return o; const std::vector<Dot> d = dots(w->p, 3); size_t at_ = 0; float best = 9e9f; for (size_t i = 0; i < d.size(); ++i) if (const float f = flat(d[i].at, E.at); f < best) best = f, at_ = i;
    o.way = w->id; o.left = (E.at[0] - d[at_].at[0]) * d[at_].side[0] + (E.at[1] - d[at_].at[1]) * d[at_].side[1] > 0; o.bits = R.walk_both ? 3 : o.left ? 2 : 1; o.away = (w->look.walks & o.bits) == o.bits && std::fabs(w->look.walk_wide - R.walk_wide) < .01f; return o;
}
bool on_land(const Way& w) { return std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 0; }); }
Way* foot_under() { const Only only_(2); return way(near_road(E.at[0], E.at[1], .3f, 0, false).way); } // the mouse is on a sidewalk of its own
void as_path(Look& l) { l.there = 1; l.back = 0; l.mid = 0; l.shoulder = kPathEdge; l.lane = R.path_wide - 2 * kPathEdge; }
void path_to(float v) { R.path_wide = std::clamp(std::round(v * 4) / 4, kPathLeast, kPathMost); as_path(R.looks[0]); if (!R.style) as_path(R.look); settings_changed(); } // how wide the next path gets
void walk_to(float v) // how wide the next ones get
{
    R.walk_wide = std::clamp(std::round(v * 4) / 4, kWalkLeast, kWalkMost); if (R.look.foot) R.look.lane = R.walk_wide; settings_changed();
}
void walk_click()
{
    if (const Way* const f = foot_under()) { const int id = f->id; if (std::fabs(f->look.lane - R.walk_wide) < .01f) { say("It is as wide as that already", kDim); return; } touch_roads(); way(id)->look.lane = R.walk_wide; const std::vector<int> ids{id}; if (R.fit) rise::follow(ids), fit_ways(ids); end_stroke(); say("Sidewalk, " + length(R.walk_wide) + " wide", kAccent); return; }
    const WalkAt o = walk_at(); if (!o.way) { say("Click a street, on the side where you want it", kDim); return; } if (!on_land(*way(o.way))) { say("Sidewalks lie on the ground, not on a bridge", kDim, 3); return; }
    touch_roads(); Look& k = way(o.way)->look; if (o.away) k.walks &= ~o.bits; else k.walks |= o.bits, k.walk_wide = R.walk_wide; if (R.fit) { const std::vector<int> ids{o.way}; rise::follow(ids); for (const int n : {way(o.way)->from, way(o.way)->to}) if (const Node* const q = node(n); q && pad(*q)) fit_ring(*q); fit_ways(ids); } end_stroke(); say(o.away ? "Sidewalk removed" : R.walk_both ? "Sidewalks on both sides" : "Sidewalk", kAccent);
}
void walk_shown(float s) // where it would come to lie, or what would go
{
    const WalkAt o = walk_at(); const Way* const w = way(o.way); if (!w) return; std::vector<Dot> d = dots(w->p, 4); const float len = std::max(.1f, d.back().s), in_ = w->look.width() / 2; for (const bool left : {false, true}) if (o.bits & (left ? 2 : 1)) { float x = 0, y = 0; bool had = false; for (const Dot& q : d) { const float g = (left ? 1.f : -1.f) * (in_ + R.walk_wide / 2), a[3] = {q.at[0] + q.side[0] * g, q.at[1] + q.side[1] * g, q.at[2] + .2f}; float u = 0, v = 0; const bool ok = kind_at(*w, q.s / len) == 0 && on_screen(a[0], a[1], a[2], &u, &v); if (ok && had) { const Colour c = o.away ? kWrong : kMark; line(x, y, u, v, {c.r, c.g, c.b, .55f}, std::max(2 * s, per_metre(a) * R.walk_wide * .8f)); } x = u; y = v; had = ok; } }
}
std::string walk_info() { if (const Way* const f = foot_under()) return "This one is " + length(f->look.lane) + " wide" + (std::fabs(f->look.lane - R.walk_wide) < .01f ? "" : ". Click: " + length(R.walk_wide)); const WalkAt o = walk_at(); return !o.way ? "Click a street, on the side where you want it" : o.away ? "Click: this sidewalk goes" : R.walk_both ? "Click: sidewalks on both sides, " + length(R.walk_wide) + " wide" : "Click: a sidewalk on this side, " + length(R.walk_wide) + " wide"; }
