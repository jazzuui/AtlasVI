// roads_view.inl: working with roads by mouse, and how they look on the screen

enum RoadTool { Hand, Draw, Move, Round, Change, Erase, Curve, Spline, PaveWalk /* sidewalks */ }; constexpr int RoadTools = 9; constexpr int kRoadBar[] = {Hand, Draw, Curve, Spline, Round, Change, Erase, PaveWalk}; constexpr int RoadBar = 8; /* Draw, Curve and Spline are the tool Draw with another R.shape: straight from click to click, one bend, and as many as one likes */ /* the tools one sees: Hand and Move (the points) are one tool since 2026-12-29, the hand. A press decides which of the two it is: on a road Move, beside it Hand */ constexpr const char* kRoadTool[RoadTools] = {"Hand", "Straight", "Point", "Roundabout", "Upgrade", "Remove", "Bend", "Spline", "Sidewalk"};
struct Style { const char* name; Look look; };
constexpr Look foot_look() { Look k; k.there = 1; k.back = 0; k.lane = 2; k.mid = k.shoulder = 0; k.surface = 2; k.traffic = false; k.sits = OnGround; k.foot = true; return k; }
constexpr float kPathLeast = 1.5f, kPathMost = 5, kPathUsual = 3, kPathEdge = .3f; // how wide a path is
constexpr Style kStyle[] = {{"Path", {1, 0, kPathUsual - 2 * kPathEdge, 0, kPathEdge}}, {"Street", {1, 1, 3.2f, 0, 1.2f}}, {"Main road", {2, 2, 3.4f, 1, 1}}, {"Highway", {2, 2, 3.7f, 6, 2.5f}}, {"One way", {1, 0, 3.6f, 0, 1}}, {"Exit ramp", {1, 0, 4.2f, 0, 1.6f}}, {kFootStyle, foot_look()}};
constexpr int Styles = 7;
struct { bool moss = false; /* cobblestone comes with moss */ float path_wide = kPathUsual; int road = 1; /* the last kind that is no sidewalk */ bool walk_both = true; float walk_wide = 2; /* the tool Sidewalk */ bool circle = false; /* the tool Roundabout makes a turning circle */ float turn = kTurnUsual; bool on = false; int tool = Draw, shape = 0 /* of Draw: 0 straight, 1 one bend, 2 a spline */, style = 1; Look look = kStyle[1].look, looks[Styles] = {kStyle[0].look, kStyle[1].look, kStyle[2].look, kStyle[3].look, kStyle[4].look, kStyle[5].look, kStyle[6].look}; /* each kind's own */ float lift = 0, radius = 22; bool fit = true, old = true, bridge = false, through = false; float deep = 0; /* a tunnel: how far below the straight line */ std::vector<int> last; double last_at = -1e9; /* the road that was just laid */ std::vector<Bend> now; int start = 0; int grab_way = 0, grab_point = -1, grab_node = 0; float grab_up = 0, grab_z = 0; Near near_; bool moved = false; int old_from = -1, old_to = -1; int up_way = 0, up_way2 = 0; float up_s = 0, up_s2 = 0, up_at[3]{}; } R;
constexpr Colour kTar{.13f, .14f, .16f, 1}, kBridge{.30f, .33f, .37f, 1}, kPaint{.93f, .90f, .80f, .95f}, kYellow{1, .77f, .25f, .95f}, kTunnel{.62f, .70f, .71f, .55f};

void road_enough(); // right click or Enter
void drop_road() { if (!R.now.empty()) { R.now.clear(); R.start = 0; if (g_stroke_roads) { g_roads = *g_stroke_roads; g_stroke_roads.reset(); } } }
bool foot_now() { return R.tool == Draw && R.look.foot; } // a sidewalk of its own is being drawn
int sits_now() { return foot_now() ? OnGround : R.bridge ? AsBridge : R.through ? Through : OnGround; }
float lift_now() { return R.bridge && !foot_now() ? std::max(0.f, R.lift) : 0; } // on the ground is on the ground: only a bridge can be raised
void hold_height(const float* a) { R.grab_up = over_rest(a); R.grab_z = a[2]; } // the point that is being pulled: how high it lies over the land, and at all
void go_through(std::vector<int> ids); void lift_roads(float d); void sit(int how); // pick.inl
std::string next_text() { return R.bridge ? "Bridge, " + length(R.lift) + " over the land" : !R.through ? "On the ground" : R.deep > 0 ? "Tunnel, " + length(R.deep) + " deeper" : "Tunnel: straight through the hills"; }
int road_meant() // no road is being drawn: the key means the one the mouse points at, or the one that was laid just now
{
    if (R.near_.way) return R.near_.way; std::erase_if(R.last, [](int id) { return !way(id); }); return !R.last.empty() && now() - R.last_at < 20000 ? R.last.front() : 0;
}
double g_pressed = -1e9; bool fresh_press() { const double t = now(); const bool o = t - g_pressed > 350; g_pressed = t; return o; } // not a key that is still held: only then a road turns from a bridge into one on the ground, or from that into a tunnel
void road_height(bool up) // the keys for higher and lower with a tool in the hand that draws: up from a tunnel over the ground to a bridge, down the other way round. Also while one draws
{
    if (R.tool != Draw) { say("Pick a road with the Hand first", kDim); return; } if (foot_now()) { say("A sidewalk lies on the ground", kDim); return; }
    if (const int id = R.now.empty() && !R.bridge ? road_meant() : 0) { const std::vector<int> all = Z.ways; Z.ways = !R.near_.way ? R.last : std::vector<int>{id}; lift_roads(up ? 1.f : -1.f); Z.ways = all; R.last_at = now(); if (const Way* const w = way(id)) R.through = w->look.sits == Through, R.deep = 0; /* the next one is made like it */ return; } // with Bridge picked they set how high the next bridge is
    const bool fresh = fresh_press(); if (up) { if (R.bridge) R.lift = std::min(R.lift + 1, 80.f); else if (!R.through) { say("It lies on the ground. Pick Bridge to raise it", kDim); return; } else if (R.deep > 0) R.deep = std::max(0.f, R.deep - 1); else if (fresh) R.through = false; }
    else if (R.bridge) { if (R.lift > 0) R.lift = std::max(0.f, R.lift - 1); else if (fresh) R.bridge = false; } else if (!R.through) R.through = true, R.deep = 0; else if (R.deep > 0 || fresh) R.deep = std::min(R.deep + 1, 60.f);
    say(next_text(), kAccent, 3);
}
namespace roadlook { uint32_t of(int surface); } // has a road of this surface a look of its own? strips.inl, looks.inl
bool on_bridge() { return R.tool == Draw && R.bridge; } // the road one is about to draw is a bridge: no gravel, no dirt, no cobblestone
bool paved_style(int i) { return i == 3 || i == 5; } // highways and their exit ramps are never gravel or dirt
bool only_paved() { return on_bridge() || paved_style(R.style); }
bool may_be(int surface) { return !(on_bridge() ? no_deck(surface) : paved_style(R.style) && loose(surface)); } // can the road one is about to draw be made of this?
int shown_top() { return may_be(R.look.surface) ? R.look.surface : 2; } // what the page Roads shows as picked: what will really lie there
Near near_seen(float sx, float sy, float reach, bool ends);
Bend bend_here(const float* at_) { Bend b; b.straight = R.tool != Draw || !R.shape; b.at[0] = at_[0]; b.at[1] = at_[1]; b.at[2] = std::max(rest_at(at_), std::min(std::max(at_[2], 0.f) + .2f + lift_now(), kLandTop)); return b; }
int road_tool() { return R.tool == Move ? Hand : R.tool == Draw ? R.shape == 1 ? Curve : R.shape == 2 ? Spline : Draw : R.tool; } // the button that is lit
Near road_seen(int without) // what the mouse holds on to: 24 dots of a full HD screen, 8 to 40 m. Alt: nothing, for a road that only lies beside or over another one
{
    if (R.tool == Draw && E.held[VK_MENU]) return {}; const auto kind_ = [&] { if (R.tool == Hand || R.tool == Erase || R.tool == Move) { if (without) for (const Way& w : g_roads.ways) if (w.from == without || w.to == without) return w.look.foot ? 2 : 1; return without ? 1 : 0; } return foot_now() ? 2 : 1; }; const Only only_(kind_()); if (E.mx >= 0 && !without) { const float px = 14 * std::max(.6f, g_view_h / 1080); Near n = near_seen(E.mx, E.my, px, R.tool != Change); if ((R.tool == Erase || (R.tool == Hand && E.held[VK_SHIFT])) && n.node && !node(n.node)->ring) n = near_seen(E.mx, E.my, px, false); if (n.any() || R.tool == Hand) return n; }
    const float away = std::hypot(E.at[0] - E.x, E.at[1] - E.y, E.at[2] - E.z), reach = std::clamp(away * 2 * std::tan(kLens / 2) * 24 / 1080, 8.f, 40.f);
    const Near n = near_road(E.at[0], E.at[1], reach, without, R.tool != Change); return n.any() || !R.old || g_only == 2 || (R.tool != Draw && R.tool != Change && !without) || (R.tool == Draw && std::fabs(lift_now()) >= kLevel) ? n : near_old(E.at[0], E.at[1], reach);
}
Near snap_seen(int without) // the end of the way over an old stone bridge as well, for a road that begins or ends there
{
    const Near n = road_seen(without); if ((R.tool != Draw && !without) || !(without ? walked_node(without) : R.look.walked()) || E.held[VK_MENU] || (R.tool == Draw && std::fabs(lift_now()) >= kLevel) || (without && (!node(without) || pad(*node(without))))) return n;
    const float away = std::hypot(E.at[0] - E.x, E.at[1] - E.y, E.at[2] - E.z), reach = std::clamp(away * 2 * std::tan(kLens / 2) * 24 / 1080, 5.f, 14.f); WayEnd e, q; bool any = false; if (E.mx >= 0) { // the one that is seen under the mouse
        float best = 24 * std::max(.6f, g_view_h / 1080), x, y; for (size_t i = 0; i < g_things.size(); ++i) if (const Thing& t = g_things[i]; old_bridge(t.model) && std::hypot(t.at[0] - E.x, t.at[1] - E.y) < 1500) if (const Item* const m = item_of(t.model)) for (const bool ahead : {false, true}) { way_end_of(t, *m, ahead, q); if (on_screen(q.at[0], q.at[1], q.at[2], &x, &y) && std::hypot(x - E.mx, y - E.my) < best) best = std::hypot(x - E.mx, y - E.my), e = q, e.thing = static_cast<int>(i), any = true; } }
    if (!any && !way_end(E.at[0], E.at[1], reach, e)) return n; if (n.node && flat(n.at, E.at) <= flat(e.at, E.at) + .3f) return n; // a road that ends there already, or something nearer, is meant itself
    bool foot = foot_now(); if (without) { foot = false; for (const Way& w : g_roads.ways) if (w.from == without || w.to == without) foot |= w.look.foot; } Near o; o.span = 1 + e.thing; o.d = flat(e.at, E.at); std::memcpy(o.at, e.at, 12); if (foot) o.at[2] -= kFootOver; return o;
}
Near point_near(int id) { Near n; if (const Node* const q = node(id)) { n.node = id; n.d = flat(q->at, E.at); std::memcpy(n.at, q->at, 12); } return n; }
Near snap_road(int without = 0) // a place too close to a point is that point: junctions never lie over each other
{
    const Near n = snap_seen(without); if (n.node || n.old >= 0 || n.span || (R.tool != Draw && !without) || E.held[VK_MENU]) return n; float at_[3]; if (n.way) std::memcpy(at_, n.at, 12); else std::memcpy(at_, bend_here(E.at).at, 12); if (without && !n.way) return n;
    float half = R.look.width() / 2; if (without) half = node_half(without); if (const Way* const w = way(n.way)) half = std::max(half, w->look.width() / 2); const Only only_(foot_now() || (way(n.way) && way(n.way)->look.foot) ? 2 : 1); const int c = crowded(at_, half, without); return c && !(without && short_link(c, without)) ? point_near(c) : n;
}
bool edge_of(float* at_); // rings.inl
bool bridges_off(const std::vector<Bend>& p); void bridges_on(std::vector<int>& ids); void way_rest(float* at_); // way_ends.inl: before and after a road is laid that comes near an old stone bridge
void bridge_bend(std::vector<Bend>& p) // a straight road leaves a bridge along its way, and only then turns to where it was drawn: else a wedge of grass lay between the two
{
    for (const bool end : {false, true}) { if (p.size() < 2) return; const size_t k = end ? p.size() - 1 : 0, j = end ? k - 1 : 1; float o[2]; if (!p[k].straight || !way_off(p[k].at, o)) continue; const float dx = p[j].at[0] - p[k].at[0], dy = p[j].at[1] - p[k].at[1], l = std::hypot(dx, dy), c = l > 1 ? (dx * o[0] + dy * o[1]) / l : 1; if (c > .9985f || c < -.2f || l < 12) continue;
        p[k].straight = false; if (l < 30) { p[j].straight = false; continue; } const float t = std::clamp(l * .3f, 10.f, 26.f) / l; Bend b; for (int i = 0; i < 3; ++i) b.at[i] = p[k].at[i] + (p[j].at[i] - p[k].at[i]) * t; b.at[2] = std::max(b.at[2], rest_at(b.at)); p.insert(p.begin() + static_cast<std::ptrdiff_t>(end ? k : 1), b); }
}
std::vector<Bend> with_mouse() // the road being drawn, as it would be with one more click
{
    std::vector<Bend> p = R.now; if (p.empty() || !E.hit) return p;
    Bend b = bend_here(E.at); if (foot_now()) edge_of(b.at); if (R.near_.any()) std::memcpy(b.at, R.near_.at, 12);
    if (flat(b.at, p.back().at) > 2) p.push_back(b); if (p.size() < 2) return p;
    if (const Node* n = node(R.start); n && n->ring) onto_ring(*n, p[1].at, p[0].at); if (const Node* n = node(R.near_.node); n && n->ring && p.size() > R.now.size()) onto_ring(*n, p[p.size() - 2].at, p.back().at);
    const bool more_ = p.size() > R.now.size(); if (!E.held[VK_MENU] && R.look.walked()) bridge_bend(p); float d[2], e[2]; const float least = R.shape ? kSharp : .2f; const auto off_ = [&](const Bend& a, const Bend& b, float* o) { const float x = b.at[0] - a.at[0], y = b.at[1] - a.at[1]; return !a.straight && R.look.walked() && way_off(a.at, o) && (x * o[0] + y * o[1]) / std::max(1e-3f, std::hypot(x, y)) > least; }; const float* const f = R.start ? start_way(R.start, p[1].at, d, 0, least) ? d : nullptr : off_(p[0], p[1], d) ? d : nullptr; const float* l = nullptr; if (R.near_.span && more_ && off_(p.back(), p[p.size() - 2], e)) { e[0] = -e[0]; e[1] = -e[1]; l = e; } if (R.shape && R.near_.node && p.size() > R.now.size() && start_way(R.near_.node, p[p.size() - 2].at, e, 0, least)) { e[0] = -e[0]; e[1] = -e[1]; l = e; }
    if (R.through && !R.bridge) { even_out(p, f, l, R.deep); follow_land(p, f, l, true); return p; } soften(p, f, l); follow_land(p, f, l); if (R.bridge) over_land(p, f, l, R.look.width() / 2); return p;
}
bool finish_road(int end)
{
    if (R.now.size() < 2) { drop_road(); return false; }
    touch_roads(); Way w; w.id = g_roads.next++; w.look = R.look; w.look.sits = sits_now(); w.style = kStyle[R.style].name; w.p = R.now; const bool by_bridge = !E.held[VK_MENU] && w.look.walked() && bridges_off(w.p); if (by_bridge) { bridge_bend(w.p); if (w.look.sits == OnGround) { if (!R.start) way_rest(w.p.front().at); if (!end) way_rest(w.p.back().at); } } w.from = R.start ? R.start : add_node(w.p.front().at); w.to = end ? end : add_node(w.p.back().at); if (!R.start && R.old_from >= 0) node(w.from)->old = R.old_from; if (!end && R.old_to >= 0) node(w.to)->old = R.old_to;
    int met = static_cast<int>(R.start || R.old_from >= 0) + static_cast<int>(end || R.old_to >= 0); settle(w, true); const float steep = steepest(w.p); std::vector<int> ids{w.id}; g_roads.ways.push_back(std::move(w)); int over_old = 0; if (!E.held[VK_MENU]) over_old = laid_over(ids), met += join_roads(ids, R.old);
    for (const int id : ids) find_parts(*way(id)); rise::follow(ids); if (sits_now() == Through && R.deep > 0) { rise::start(ids); Roads was = g_roads; for (const auto& l : rise::parted(ids)) rise::move(l, -R.deep, true, nullptr); rise::carry_land(was, ids); } else if (R.fit) fit_ways(ids); if (by_bridge) bridges_on(ids); R.last = ids; R.last_at = now(); R.now.clear(); R.start = 0; R.old_from = R.old_to = -1; end_stroke();
    char t[80]; std::snprintf(t, sizeof t, "Steep! %.0f %% at the steepest", steep * 100); if (steep > .12f) say(t, kRed, 5); else if (over_old) say("Your new road takes the place of the old one", kAccent); else if (met) { std::snprintf(t, sizeof t, met > 1 ? "There is your %s, with %d junctions!" : "There is your %s, with a junction!", R.look.foot ? "sidewalk" : "road", met); say(t, kAccent); } else say(R.look.foot ? "There is your sidewalk!" : "There is your road!", kAccent); return true;
}
bool goes_on() { const Node* const n = node(R.start); return n && !n->ring && arms(R.start) == 1; } // from the end of a road: its direction is known
bool g_long_draw = false; // only the tests: a road of many clicks
void road_enough() { if (R.shape == 2 || g_long_draw) finish_road(0); else drop_road(); }
void done_moving(); float* point_at(); bool point_rises(); void point_done(); void point_drop(); void point_take(int node_, int way_, int k, bool fresh); bool point_kept(); bool point_ground(); const float* point_seen(); bool point_of(const Way& w); // points.inl
int close_point(const Way& w, const Near& n) // a new point here would lie too close to one of its neighbours: that one is taken. -1, -2: an end of the road, 0: there is room
{
    const int a = std::clamp(n.seg, 0, static_cast<int>(w.p.size()) - 2), b = a + 1, last = static_cast<int>(w.p.size()) - 1; const float da = flat(w.p[static_cast<size_t>(a)].at, n.at), db = flat(w.p[static_cast<size_t>(b)].at, n.at); const int k = da <= db ? a : b; if (std::min(da, db) >= std::max(8.f, w.look.width())) return 0;
    if (k == 0 || k == last) { const Node* const q = node(k ? w.to : w.from); return !q || q->ring ? 0 : k ? -2 : -1; } return k;
}
void roads_away(const std::vector<int>& ids); // pick.inl
#include "rings.inl"
void road_click()
{
    point_done();
    const Near n = snap_road();
    if (R.tool == Draw) {
        if (!n.any()) if (const Only only_(foot_now() ? 2 : 1); crowded(bend_here(E.at).at, R.look.width() / 2)) { say("Too close to another point: click on it, or farther away"); return; } // only with Alt: else it would have been taken
        touch_roads(); int here = n.node; if (!here && n.way) here = split(n.way, n.seg, n.t);
        if (R.now.empty()) { R.start = here; Bend b = bend_here(E.at); if (foot_now()) edge_of(b.at); if (const Node* q = node(here)) std::memcpy(b.at, q->at, 12); else if (n.old >= 0 || n.span) std::memcpy(b.at, n.at, 12); R.old_from = n.old; if (WayEnd e; R.tool == Draw && !R.look.walked() && !E.held[VK_MENU] && way_end(E.at[0], E.at[1], 5, e)) say("This bridge is for walking: a path or a sidewalk holds on to it", kDim, 4); R.old_to = -1; R.now.push_back(b); say(R.shape == 2 ? "Click along the way, right click to finish" : R.shape && !goes_on() ? "Now click a place in the middle of the bend" : "Now click where it should end"); return; }
        Bend b = bend_here(E.at); if (foot_now()) edge_of(b.at); if (const Node* q = node(here)) std::memcpy(b.at, q->at, 12); else if (n.old >= 0 || n.span) std::memcpy(b.at, n.at, 12); if (WayEnd e; n.span && way_end(R.now.back().at[0], R.now.back().at[1], .25f, e) && e.thing == n.span - 1) { say("The bridge is there already: draw on from its end"); return; } const int last_old = n.old; // along an old road one may click on and on: it only counts for the last point
        if (const float w_ = R.look.width() / 2; flat(b.at, R.now.back().at) < (foot_now() ? 3 * w_ : R.shape ? std::max(8.f, 2 * w_) : apart(w_, w_))) { say("Too close to the last point: click a little farther away"); return; }
        if (here && here == R.start) return; R.now.push_back(b); R.old_to = here ? -1 : last_old; if (R.shape == 1 && R.now.size() == 2 && goes_on()) { float d[2]; if (!start_way(R.start, b.at, d, 0, kSharp)) { R.now.pop_back(); say("That turns too sharply: click farther ahead", kRed); return; } }
        if (here || (R.shape == 2 ? false : R.shape == 1 ? R.now.size() > 2 || goes_on() : !g_long_draw)) finish_road(here); else if (R.shape == 1) say("Now click where it should end"); // two clicks are a road. It goes on from its end: that point is clicked again
    } else if (R.tool == Move) {
        point_drop(); if (!n.node && !n.way) return; touch_roads(); R.moved = false; bool fresh = false;
        if (n.node) { R.grab_node = n.node; const Node* q = node(n.node); hold_height(q->at); }
        else if (const int c = n.point < 0 ? close_point(*way(n.way), n) : 0; c < 0) { const Way& w = *way(n.way); R.grab_node = c == -1 ? w.from : w.to; const Node* q = node(R.grab_node); hold_height(q->at); }
        else { Way& w = *way(n.way); int k = c > 0 ? c : n.point; if (k < 0) { fresh = true; // a new bend where the road was taken; the line stays the same until it is pulled
                const int id = w.id, s = split(id, n.seg, n.t); if (!s) return; Way& a = *way(id); const auto z = std::find_if(g_roads.ways.begin(), g_roads.ways.end(), [&](const Way& q) { return q.from == s && q.id != id; });
                if (z == g_roads.ways.end()) { R.grab_node = s; const Node* q = node(s); hold_height(q->at); point_take(s, 0, -1, true); return; }
                k = static_cast<int>(a.p.size()) - 1; std::memcpy(a.p.back().out, z->p.front().out, 12); a.p.insert(a.p.end(), z->p.begin() + 1, z->p.end()); a.to = z->to; const int gone = z->id; std::erase_if(g_roads.ways, [&](const Way& q) { return q.id == gone; }); find_parts(*way(id)); tidy(); }
            R.grab_way = n.way; R.grab_point = k; const Bend& b = way(n.way)->p[static_cast<size_t>(k)]; hold_height(b.at); }
        point_take(R.grab_node, R.grab_way, R.grab_point, fresh);
    } else if (R.tool == Change) {
        if (!n.any()) return; touch_roads(); Near k = n; if (n.old >= 0) { if (!wake_old(n.old)) return; k = near_road(n.at[0], n.at[1], 8, 0, false); } const Way* const w = way(k.way); if (!w) return;
        R.up_way = R.up_way2 = w->id; R.up_s = R.up_s2 = k.share * long_(*w); std::memcpy(R.up_at, E.at, 12); R.moved = false;
    } else if (R.tool == PaveWalk) walk_click(); else if (R.tool == Round && R.circle) turn_click(n); else if (R.tool == Round) {
        if (ring_click(n)) return; touch_roads(); int here = n.node; if (!here && n.way) here = split(n.way, n.seg, n.t); if (!here) { const Bend b = bend_here(E.at); here = add_node(b.at); }
        Node& q = *node(here); q.ring = true; q.turn = 0; q.radius = R.radius; q.lanes = std::clamp(R.look.there, 1, 4); q.surface = std::clamp(R.look.surface, 0, Surfaces - 1); clear_ring(here); for (Way& w : g_roads.ways) if (w.from == here || w.to == here) settle(w); if (R.fit) { std::vector<int> at_; for (const Way& w : g_roads.ways) if (w.from == here || w.to == here) at_.push_back(w.id); rise::follow(at_); fit_ring(q); fit_ways(at_); } tidy(); end_stroke(); say("Round and round!", kAccent);
    } else {
        if (!n.node && !n.way) return; touch_roads();
        if (Node* q = node(n.node); q && q->ring) { q->ring = false; tidy(); std::vector<int> ids; for (Way& w : g_roads.ways) if (w.from == n.node || w.to == n.node) settle(w), ids.push_back(w.id); rise::follow(ids); if (R.fit) fit_ways(ids); }
        else if (q && q->turn > 0) { circle_off(n.node); end_stroke(); say("Turning circle removed"); return; }
        else { int id = n.way; if (!id) { for (const Way& w : g_roads.ways) if (w.from == n.node || w.to == n.node) id = w.id; } roads_away({id}); }
        end_stroke(); say("Removed");
    }
}
std::vector<Section> chosen_part() // what the upgrade tool would change now: the road under the mouse, or the part one drags along
{
    if (R.up_way) { if (R.moved) return stretch(R.up_way, R.up_s, R.up_way2, R.up_s2); const Way* w = way(R.up_way); return w ? std::vector<Section>{{w->id, 0, long_(*w), true}} : std::vector<Section>{}; }
    const Way* w = way(R.near_.way); return w ? std::vector<Section>{{w->id, 0, long_(*w), true}} : std::vector<Section>{};
}
float g_press[2]{-1, -1}; // where the mouse went down with the hand; -1: not with the mouse
bool too_close(const float* to) // the point in the hand, to the next ones of its own roads
{
    const auto near_ = [&](const Way& w, size_t k, float least) { const auto bad = [&](size_t o) { const float d = flat(w.p[o].at, to); return d < least && d < flat(w.p[o].at, w.p[k].at); }; return (k && bad(k - 1)) || (k + 1 < w.p.size() && bad(k + 1)); }; // farther away it may always go
    if (const Way* const w = way(R.grab_way)) return near_(*w, static_cast<size_t>(R.grab_point), std::max(8.f, w->look.width()));
    if (const Node* const n = node(R.grab_node); n && !n->ring) for (const Way& w : g_roads.ways) if (w.from != w.to && (w.from == n->id || w.to == n->id)) { const Node* const o = node(w.from == n->id ? w.to : w.from); if (o && !o->ring && near_(w, w.from == n->id ? 0 : w.p.size() - 1, w.p.size() > 2 ? std::max(8.f, w.look.width()) : apart(node_half(w.from), node_half(w.to)))) return true; }
    return false;
}
void road_drag()
{
    if (R.up_way) { if (flat(E.at, R.up_at) > 8) R.moved = true; Near n = snap_road(); if (const Way* w = way(n.way)) { R.up_way2 = w->id; R.up_s2 = n.share * long_(*w); } return; }
    if (!R.grab_node && !R.grab_way) return; if (const Way* const w = way(R.grab_way); !R.grab_node && (!w || R.grab_point < 1 || R.grab_point + 1 >= static_cast<int>(w->p.size()))) return; /* it went into a roundabout, and is gone */ float to[3] = {E.at[0], E.at[1], rest_at(E.at) + R.grab_up}; if (R.grab_up < -1.5f) to[2] = std::min(rest_at(E.at), R.grab_z); /* what lies in the land or under a hill stays at its height, not at its depth: else a pulled point went down under the sea where the hill ends */ if (g_press[0] >= 0 && !R.moved && std::hypot(E.mx - g_press[0], E.my - g_press[1]) < 6 * std::max(.6f, g_view_h / 1080)) return; /* a click is no pull, also where the road lies over the land */ const float* was = R.grab_node ? node(R.grab_node)->at : way(R.grab_way)->p[static_cast<size_t>(R.grab_point)].at;
    if (flat(to, was) < .3f && std::fabs(to[2] - was[2]) < .05f) return; if (!R.moved && flat(to, was) < 2 && std::fabs(to[2] - was[2]) < .3f) return; R.moved = true;
    if (too_close(to)) { say("Points of a road can't be closer than that", kDim, 1.5f); return; } if (const Node* const q = node(R.grab_node); q && q->ring && !ring_pulled(*q, to)) return;
    if (R.grab_node) { if (Node* const q = node(R.grab_node); !q->ring) { R.near_ = snap_road(q->id); if (R.near_.node && short_link(R.near_.node, q->id)) R.near_ = {}; if (R.near_.any() && std::fabs(R.near_.at[2] - to[2]) < kLevel && !(node(R.near_.node) && node(R.near_.node)->ring)) std::memcpy(to, R.near_.at, 12); q->old = -1; } std::memcpy(node(R.grab_node)->at, to, 12); for (Way& w : g_roads.ways) if (w.from == R.grab_node || w.to == R.grab_node) settle(w); }
    else { Way& w = *way(R.grab_way); const size_t k = static_cast<size_t>(R.grab_point); std::memcpy(w.p[k].at, to, 12); w.p[k].straight = false; if (k == 1) w.p.front().straight = false; if (k + 2 == w.p.size()) w.p.back().straight = false; settle(w); /* pulled: from here on a curve */ }
}
void road_let_go()
{
    if (R.up_way) {
        const std::vector<Section> all = chosen_part(); const float l = upgrade(all, R.look, kStyle[R.style].name, R.fit); R.up_way = R.up_way2 = 0; R.moved = false; tidy();
        if (l < 1) { if (g_stroke_roads) { g_roads = *g_stroke_roads; g_stroke_roads.reset(); } say("There is no road between these two", kDim); return; } end_stroke(); say(length(l) + " changed to: " + kStyle[R.style].name, kAccent); return;
    }
    if (!R.grab_node && !R.grab_way) return; const int n = R.grab_node, w = R.grab_way; R.grab_node = R.grab_way = 0; R.grab_point = -1;
    if (!R.moved) { if (point_kept()) return; if (g_stroke_roads) { g_roads = *g_stroke_roads; g_stroke_roads.reset(); } return; }
    // dropped on another road: they join; pulled across one: a junction too
    std::vector<int> ids; for (const Way& q : g_roads.ways) if (q.id == w || (n && (q.from == n || q.to == n))) ids.push_back(q.id); int met = 0;
    if (Node* const q = node(n); q && !q->ring && !E.held[VK_MENU]) { Near k = snap_road(n); if (k.node && short_link(k.node, n)) k = {}; if (k.any() && !k.span && std::fabs(k.at[2] - q->at[2]) < kLevel) { ++met; if (k.old >= 0) q->old = k.old; else { const int keep = k.node ? k.node : split(k.way, k.seg, k.t); meet(n, keep); if (node(keep) && node(keep)->ring) for (const int id : ids) if (Way* const z = way(id)) settle(*z); } } }
    bool by_bridge = false; if (Node* const q = node(n); q && !pad(*q) && !E.held[VK_MENU] && walked_node(n) && way_off(q->at, nullptr)) for (const int id : ids) if (const Way* const z = way(id); z && !by_bridge && bridges_off(z->p)) { by_bridge = true; if (rise::on_ground(id)) way_rest(q->at); } if (by_bridge) for (const int id : ids) if (Way* const z = way(id)) settle(*z);
    std::erase_if(ids, [](int id) { return !way(id); }); if (!E.held[VK_MENU]) met += join_roads(ids, R.old); for (const int id : ids) find_parts(*way(id)); rise::follow(ids);
    if (R.fit) { if (const Node* q = node(n); q && q->ring) fit_ring(*q); fit_ways(ids); } if (by_bridge) bridges_on(ids); end_stroke(); if (by_bridge && !met) say("It holds on to the bridge now", kAccent); if (met) say(met > 1 ? "They meet now, with junctions" : "They meet now, with a junction", kAccent);
}

// ---- how they look ----
bool hidden(const float* a) // is land in front of it?
{
    const float dx = a[0] - E.x, dy = a[1] - E.y, dz = a[2] + .6f - E.z; for (int i = 1; i < 14; ++i) { const float t = static_cast<float>(i) / 14; if (height(E.x + dx * t, E.y + dy * t) > E.z + dz * t) return true; } return false;
}
bool real_road(int way_);
// The blueprint: a road being drawn, about to change, picked or about to go. It lies in the world as see-through pieces of the game (plans_tick in strips.inl), so whatever stands in front of it covers it; only where no piece lies yet it is painted on the screen.
struct Plan { std::vector<Bend> p; std::vector<Stretch> parts; Look look; Taper t0, t1; float cut0 = 0, cut1 = 0; int mark = 1; };
std::vector<Plan> g_plan; double g_plan_at = -1e9; struct Shown { int plan; float a, b; }; std::vector<Shown> g_plan_shown; // the plans of this picture; which stretches of them lie there as pieces
bool plan_shown(int plan, float s) { if (plan >= 0) for (const Shown& q : g_plan_shown) if (q.plan == plan && s >= q.a - .5f && s <= q.b + .5f) return true; return false; }
void draw_road(const std::vector<Bend>& p, const std::vector<Stretch>& parts, const Look& l, float s, int mark, float cut0 = 0, float cut1 = 0, Taper t0 = {}, Taper t1 = {}, int plan = -1) // plan: its number among the blueprints. cut: so far from an end lies a junction, without lines; t0, t1: narrower towards that end
{
    const bool soft = t0.len > 0 || t1.len > 0; const std::vector<Dot> d = dots(p, soft ? 3.f : 6.f); if (d.size() < 2) return; const float half = l.width() / 2, len = std::max(.1f, d.back().s); struct P { bool ok; float x, y; }; const auto at_ = [&](const Dot& e, float side) { P q{}; q.ok = on_screen(e.at[0] + e.side[0] * side, e.at[1] + e.side[1] * side, e.at[2] + .1f, &q.x, &q.y); return q; };
    bool last_ok = false; P m0{}, a0{}, b0{}, l0{}, r0{};
    for (size_t i = 0; i < d.size(); ++i) {
        const Dot& e = d[i]; int k = 0; for (const Stretch& q : parts) if (e.s / len <= q.until + 1e-4f) { k = q.kind; break; }
        const bool lines = e.s >= cut0 && e.s <= len - cut1; const float away = std::hypot(e.at[0] - E.x, e.at[1] - E.y); const bool show = away < 1500 && (k == 2 || !hidden(e.at)); float wide = half, mid = l.mid; width_at(l, t0, t1, e.s, len, &wide, &mid); const P m = at_(e, 0), a = at_(e, wide), b = at_(e, -wide), y = at_(e, mid / 2 + (l.back && mid < .5f ? .12f : 0)), z = at_(e, -mid / 2 - (l.back && mid < .5f ? .12f : 0)); const bool ok = show && m.ok && a.ok && b.ok && y.ok && z.ok;
        if (ok && last_ok && (k == 2 || !plan_shown(plan, e.s))) {
            const float dx = m.x - m0.x, dy = m.y - m0.y, n = std::max(.01f, std::hypot(dx, dy)), w0 = std::fabs((a0.x - b0.x) * dy - (a0.y - b0.y) * dx) / n, w1 = std::fabs((a.x - b.x) * dy - (a.y - b.y) * dx) / n, w = std::min((w0 + w1) / 2, 900.f);
            if (k == 2) { if (i % 2) line(m0.x, m0.y, m.x, m.y, kTunnel, std::clamp(w * .3f, 1.5f * s, 8 * s)); }
            else {
                const Surface& u_ = kSurface[std::clamp(top_of(l.surface, k), 0, Surfaces - 1)]; const bool bare = l.surface == 3 || l.surface == 4 || roadlook::of(l.surface); /* paving has no lines either */ Colour c = k && l.surface < 2 ? kBridge : Colour{u_.r, u_.g, u_.b, 1}; if (mark == 1) c = {.27f, .70f, 1, .45f}; else if (mark == 2) c = {.86f, .30f, .24f, .92f}; else if (mark == 3) c = {.12f, .52f, .52f, 1}; /* being drawn; about to go; picked */ { const int strips = std::clamp(static_cast<int>(w / 14) + 1, 1, 40); // side by side, else a wide road seen at a slant is crooked
                    for (int q = 0; q < strips; ++q) { const float v = (static_cast<float>(q) + .5f) / static_cast<float>(strips), x0 = a0.x + (b0.x - a0.x) * v, y0 = a0.y + (b0.y - a0.y) * v, x1 = a.x + (b.x - a.x) * v, y1 = a.y + (b.y - a.y) * v, ex = (x1 - x0) * .04f, ey = (y1 - y0) * .04f; line(x0 - ex, y0 - ey, x1 + ex, y1 + ey, lines && l.back && l.mid >= 2 && k == 0 && std::fabs(v - .5f) * 2 * wide < mid / 2 ? Colour{.24f, .40f, .20f, 1} : c, std::max(1.5f, w / static_cast<float>(strips) * 1.12f + 1.2f)); } } // a wide middle strip stays green
                if (lines && away < 700 && !bare) { const float t = std::clamp(w * .02f, 1.f, 5 * s); line(a0.x, a0.y, a.x, a.y, k ? kText : kPaint, k ? t * 2 : t); line(b0.x, b0.y, b.x, b.y, k ? kText : kPaint, k ? t * 2 : t); if (l.back) { line(l0.x, l0.y, y.x, y.y, kYellow, t); line(r0.x, r0.y, z.x, z.y, kYellow, t); }
                    if (away < 300 && (soft ? static_cast<int>(e.s / 6 - .01f) % 2 == 0 : i % 2 == 1)) for (int side = 0; side < 2; ++side) { const int lanes = side ? l.back : l.there; const float o = l.back ? l.mid / 2 : -static_cast<float>(l.there) * l.lane / 2; for (int q = 1; q < lanes; ++q) { const float v = (o + static_cast<float>(q) * l.lane) * (side ? 1.f : -1.f); if (wide - l.shoulder - std::fabs(v) < l.lane * .6f) continue; const P u = at_(d[i - 1], v), g = at_(e, v); if (u.ok && g.ok) line(u.x, u.y, g.x, g.y, kPaint, t); } } }
            }
        }
        last_ok = ok; m0 = m; a0 = a; b0 = b; l0 = y; r0 = z;
    }
    if (l.surface == 3 || l.surface == 4 || roadlook::of(l.surface) || l.width() < 6.5f) return; // here one waits: a line over the lanes that lead to a junction, on top of everything else. Not on paths, gravel, dirt and stones
    for (const bool in : {true, false}) { const float c = in ? cut0 : cut1, to = in ? c : len - c; if (c <= 0 || len < c + 4 || !(in ? l.back : l.there)) continue; size_t i = 1; while (i + 1 < d.size() && d[i].s < to) ++i; Dot e = d[i]; const float u = std::clamp((to - d[i - 1].s) / std::max(.01f, d[i].s - d[i - 1].s), 0.f, 1.f); for (int k = 0; k < 3; ++k) e.at[k] = d[i - 1].at[k] + (d[i].at[k] - d[i - 1].at[k]) * u;
        if (std::hypot(e.at[0] - E.x, e.at[1] - E.y) > 400 || hidden(e.at) || plan_shown(plan, to)) continue; const float side = in ? 1.f : -1.f, near_ = l.back ? side * l.mid / 2 : half - l.shoulder, far_ = l.back ? side * (half - l.shoulder) : l.shoulder - half; Dot f = e; f.at[0] += e.side[1] * .6f; f.at[1] -= e.side[0] * .6f; const P p0 = at_(e, near_), p1 = at_(e, far_), q0 = at_(f, near_), q1 = at_(f, far_); if (!p0.ok || !p1.ok || !q0.ok || !q1.ok) continue;
        const float dx = p1.x - p0.x, dy = p1.y - p0.y; line(p0.x, p0.y, p1.x, p1.y, kPaint, std::clamp(std::fabs((q0.x - p0.x) * dy - (q0.y - p0.y) * dx) / std::max(.01f, std::hypot(dx, dy)), 1.5f * s, 14 * s)); }
}
void circle(const float* c, float r, Colour q, float thick, bool on_land = false)
{
    float px = 0, py = 0; bool had = false; for (int i = 0; i <= 64; ++i) { const float a = static_cast<float>(i) * kPi / 32, x = c[0] + std::cos(a) * r, y = c[1] + std::sin(a) * r; float sx, sy; const bool ok = on_screen(x, y, (on_land ? height(x, y) : c[2]) + .15f, &sx, &sy); if (ok && had) line(px, py, sx, sy, q, thick); px = sx; py = sy; had = ok; }
}
void draw_ring(const Node& n, float s)
{
    if (hidden(n.at)) return; const Surface& u_ = kSurface[std::clamp(n.surface, 0, Surfaces - 1)]; const Colour own{u_.r, u_.g, u_.b, 1}; const float w = static_cast<float>(n.lanes) * 4; const int k = 84; float x = 0, y = 0, a = 0, b = 0; // the ring lane as short thick lines
    for (int i = 0; i < k; ++i) { const float t0 = static_cast<float>(i) * 2 * kPi / k, t1 = t0 + 2 * kPi / k; const float c0[2] = {n.at[0] + std::cos(t0) * n.radius, n.at[1] + std::sin(t0) * n.radius}, c1[2] = {n.at[0] + std::cos(t1) * n.radius, n.at[1] + std::sin(t1) * n.radius}; float u = 0, v = 0, o0 = 0, o1 = 0; if (!on_screen(c0[0], c0[1], n.at[2] + .1f, &x, &y) || !on_screen(c1[0], c1[1], n.at[2] + .1f, &a, &b) || !on_screen(n.at[0] + std::cos(t0) * (n.radius + w / 2), n.at[1] + std::sin(t0) * (n.radius + w / 2), n.at[2] + .1f, &u, &v) || !on_screen(n.at[0] + std::cos(t0) * (n.radius - w / 2), n.at[1] + std::sin(t0) * (n.radius - w / 2), n.at[2] + .1f, &o0, &o1)) continue; const float dx = a - x, dy = b - y, l = std::max(.01f, std::hypot(dx, dy)); line(x - dx * .1f, y - dy * .1f, a + dx * .1f, b + dy * .1f, own, std::max(1.5f, std::fabs((u - o0) * dy - (v - o1) * dx) / l)); }
    if (loose(n.surface)) return; circle(n.at, n.radius + w / 2, kPaint, 2 * s); circle(n.at, n.radius - w / 2, kPaint, 2 * s);
}
void draw_junction(const Node& n, float s) // a round, bare piece of the widest road's surface: the lines of the roads stop before it
{
    const float r = junction_half(n.id, 0) * 1.12f, away = std::hypot(n.at[0] - E.x, n.at[1] - E.y); if (r <= 0 || away > 1500 || hidden(n.at)) return; const Way* m = nullptr; for (const Way& w : g_roads.ways) if ((w.from == n.id || w.to == n.id) && (!m || w.look.width() > m->look.width())) m = &w; if (!m) return;
    const Surface& u = kSurface[std::clamp(top_of(m->look.surface, kind_at(*m, m->from == n.id ? 0.f : 1.f)), 0, Surfaces - 1)]; const bool up = m->look.surface < 2 && kind_at(*m, m->from == n.id ? 0.f : 1.f) != 0; const Colour c = up ? kBridge : Colour{u.r, u.g, u.b, 1}; const float rx = std::cos(E.turn), ry = std::sin(E.turn); constexpr int k = 18; // strips across the view, from near to far
    for (int i = 0; i < k; ++i) { const float v = (static_cast<float>(i) + .5f) / k * 2 - 1, h = r / k * 1.4f, half = r * std::sqrt(1 - v * v), cx = n.at[0] - ry * v * r, cy = n.at[1] + rx * v * r; float x, y, a, b, p, q, o, z; const float up_ = n.at[2] + .12f; if (on_screen(cx - rx * half, cy - ry * half, up_, &x, &y) && on_screen(cx + rx * half, cy + ry * half, up_, &a, &b) && on_screen(cx + ry * h, cy - rx * h, up_, &p, &q) && on_screen(cx - ry * h, cy + rx * h, up_, &o, &z)) line(x, y, a, b, c, std::max(1.5f * s, std::hypot(o - p, z - q))); }
}
float road_cut(const Way& w, bool end) { const int id = end ? w.to : w.from; if (const Node* const n = node(id); n && n->ring) return ring_half(*n) + .3f; else if (n && n->turn > 0) if (const float m = mouth_at(w, end); m > 0) return m; const float h = junction_half(id, w.id); return h > 0 ? std::max(h + 2.5f, mouth_at(w, end)) : 0; } // lines and the middle strip begin so far from the end of a road: outside of the junction, or of the roundabout, in whose middle lane the road ends
void dot(const float* a, float r, Colour c, float s) { float x, y; if (on_screen(a[0], a[1], a[2] + .2f, &x, &y)) { box(x - (r + 2) * s, y - (r + 2) * s, 2 * (r + 2) * s, 2 * (r + 2) * s, {0, 0, 0, .55f}, (r + 2) * s); box(x - r * s, y - r * s, 2 * r * s, 2 * r * s, c, r * s); } }
void draw_plan(std::vector<Bend> p, std::vector<Stretch> parts, const Look& l, float s, int mark, float cut0 = 0, float cut1 = 0, Taper t0 = {}, Taper t1 = {})
{
    g_plan.push_back({std::move(p), std::move(parts), l, t0, t1, cut0, cut1, mark}); const Plan& g = g_plan.back(); draw_road(g.p, g.parts, g.look, s, mark, cut0, cut1, t0, t1, static_cast<int>(g_plan.size()) - 1);
}
void draw_roads(float s)
{
    g_plan.clear(); g_plan_at = now(); const KeepMeets meets; // nothing changes in here
    if (R.on && !E.settings && R.old) for (const Guide& g : g_guides) { if (!old_there(g.index)) continue; bool had = false; float px = 0, py = 0; for (size_t i = 0; i < g.p.size(); i += 2) { const auto& v = g.p[i]; float x = 0, y = 0; const bool ok = std::hypot(v[0] - E.x, v[1] - E.y) < 1200 && on_screen(v[0], v[1], v[2] + .3f, &x, &y) && !hidden(v.data()); if (ok && had) line(px, py, x, y, {kText.r, kText.g, kText.b, .38f}, 2 * s); px = x; py = y; had = ok; } }
    for (const Way& w : g_roads.ways) { float d = 9e9f; for (const Bend& b : w.p) d = std::min(d, std::hypot(b.at[0] - E.x, b.at[1] - E.y)); if (d < 2200) { const float len = long_(w); const int mark = R.on && !E.settings && R.tool == Erase && R.near_.way == w.id && !g_looking ? 2 : in_(Z.ways_, w.id) ? R.tool == Hand && R.on && !Z.wipe ? 3 : 2 : R.on && in_(Z.ways, w.id) ? 3 : 0; if (!mark && real_road(w.id)) continue; if (mark) draw_plan(w.p, w.parts, w.look, s, mark, road_cut(w, false), road_cut(w, true), taper_at(w, false, len), taper_at(w, true, len)); else draw_road(w.p, w.parts, w.look, s, 0, road_cut(w, false), road_cut(w, true), taper_at(w, false, len), taper_at(w, true, len)); } }
    if (!real_road(-1)) for (const Node& n : g_roads.nodes) draw_junction(n, s);
    if (!real_road(-1)) for (const Node& n : g_roads.nodes) if (n.ring && std::hypot(n.at[0] - E.x, n.at[1] - E.y) < 1200) draw_ring(n, s);
    if (!R.on || E.settings) return; if (const Node* const q = circle_held()) circle(q->at, q->turn + .4f, kYellow, 4 * s); /* the one in the hand */
    if (R.tool == Draw && !R.now.empty()) { Way w; w.p = with_mouse(); w.look.sits = sits_now(); if (w.p.size() > 1) { find_parts(w); draw_plan(w.p, w.parts, R.look, s, 1); if (const Only only_(R.look); !E.held[VK_MENU]) for (const Cross& c : crossings(w.p, 0, R.start, R.near_.node, R.old && !R.look.foot)) { dot(c.at, 8, kYellow, s); circle(c.at, R.look.width() / 2 + 4, kYellow, 2.5f * s); } } for (const Bend& b : R.now) dot(b.at, 5, kMark, s); }
    if (R.tool == Move || R.tool == Hand) for (const Way& w : g_roads.ways) { const bool mine = in_(Z.ways, w.id) || (R.near_.way == w.id && R.near_.way) || (R.near_.node && (w.from == R.near_.node || w.to == R.near_.node)) || point_of(w); /* the points of the road one points at or has picked */ if (mine) for (size_t i = 1; i + 1 < w.p.size(); ++i) dot(w.p[i].at, 5, kText, s); }
    const float* const picked = R.tool == Move ? point_seen() : nullptr;
    for (const Node& n : g_roads.nodes) if (std::hypot(n.at[0] - E.x, n.at[1] - E.y) < 900 && !hidden(n.at)) dot(n.at, n.ring ? 4.f : 6.f, kMark, s);
    if (picked) { const float foot[3] = {picked[0], picked[1], std::max(0.f, height(picked[0], picked[1]))}; float a, b, c, d; if (std::fabs(picked[2] - foot[2]) > .5f && on_screen(picked[0], picked[1], picked[2], &a, &b) && on_screen(foot[0], foot[1], foot[2], &c, &d)) line(a, b, c, d, kText, 2 * s); dot(picked, 12, kText, s); dot(picked, 9, kYellow, s); } // the picked point, and how high it is over the land
    if (!E.hit || E.over_ || g_looking) return;
    if (Z.frame || Z.wipe || ((R.tool == Hand || R.tool == Move) && !R.near_.any())) return;
    if (R.near_.any()) { dot(R.near_.at, 8, R.tool == Erase ? kWrong : kYellow, s); if (R.tool == Draw) circle(R.near_.at, R.look.width() / 2 + 4, kYellow, 2.5f * s); } else { float q[3] = {E.at[0], E.at[1], E.at[2] + .2f}; if (R.tool == Draw) q[2] = bend_here(E.at).at[2]; dot(q, 5, kText, s); if (q[2] - E.at[2] > .7f) { float a, b, c, d; if (on_screen(q[0], q[1], q[2], &a, &b) && on_screen(E.at[0], E.at[1], E.at[2], &c, &d)) line(a, b, c, d, kText, 2 * s); } }
    if (R.tool == Change) for (const Section& q : chosen_part()) if (const Way* w = way(q.way)) { const float len = long_(*w), a = q.a < 8 ? 0 : q.a, b = len - q.b < 8 ? len : q.b; if (b - a < 1) continue; Way z; z.p = piece(w->p, a, b); z.look.sits = w->look.sits; find_parts(z); const float h = w->look.width() / 2, m = w->look.back ? w->look.mid : 0; draw_plan(z.p, z.parts, R.look, s, 1, 0, 0, a > 0 ? taper_to(R.look, h, m, b - a) : Taper{}, b < len ? taper_to(R.look, h, m, b - a) : Taper{}); }
    if (R.tool == PaveWalk) walk_shown(s); if (R.tool == Round && R.circle) { const TurnSpot o = turn_spot(R.near_); if (!(o.have && circle_held() && o.node == Circle.id)) circle(o.at, o.have ? node(o.node)->turn : turn_wide(o.node, o.way), o.why && !o.have ? kWrong : kMark, 2.5f * s, !(o.node || o.way)); } else if (R.tool == Round) { const RingSpot o = ring_spot(R.near_); circle(o.at, R.radius, o.why ? kWrong : kMark, 2.5f * s, !(o.ring || R.near_.node || R.near_.way)); }
}
std::string road_info()
{
    char t[160]; if (R.tool == Draw && !R.now.empty()) { Way w; w.p = with_mouse(); w.look.sits = sits_now(); if (w.p.size() < 2) return R.shape == 2 ? "Click along the way. Right click or Enter: finish" : R.shape && R.now.size() == 1 && !goes_on() ? "Click a place in the middle of the bend. Right click: never mind" : "Click where it should end. Right click: never mind"; find_parts(w); const float len = dots(w.p, 6).back().s; float over_ground[3]{}, was = 0; for (const Stretch& q : w.parts) { over_ground[q.kind] += (q.until - was) * len; was = q.until; } std::snprintf(t, sizeof t, "   Steepest %.0f %%", steepest(w.p) * 100); std::string o = "Length " + length(len) + t; if (over_ground[1] > 1) o += "   Bridge " + length(over_ground[1]); if (over_ground[2] > 1) o += "   Tunnel " + length(over_ground[2]); if (!E.held[VK_MENU]) { const Only only_(R.look); const size_t k = crossings(w.p, 0, R.start, R.near_.node, R.old && !R.look.foot).size(); if (k) o += k > 1 ? "   " + std::to_string(k) + " junctions" : "   1 junction"; } return o; }
    if (R.tool == Draw) return R.near_.span ? "Start here: it goes on from the bridge. Hold Alt to draw freely" : R.near_.any() ? "Start here: it goes on from this road. Hold Alt to draw freely" : std::fabs(lift_now()) > .4f ? "Height above the land: " + length(lift_now()) : "Click where the road starts"; if (R.tool == Move) { const float* const a = point_seen(); if (!a) return "Click a road, or drag a square around some"; const float top = water_top(a[0], a[1]), land = height(a[0], a[1]), h = a[2] - std::max(top, land); return "Point " + length(std::fabs(h)) + (h < 0 ? " below" : " above") + std::string(land < top ? " the water." : " the land.") + (point_rises() || point_ground() ? " Wheel, Page Up, Page Down: higher, lower." : "") + " Delete: takes it out"; } if (R.tool == PaveWalk) return walk_info(); if (R.tool == Round) return R.circle ? turn_info() : ring_info(); if (R.tool == Change) { float l = 0; for (const Section& q : chosen_part()) l += q.b - q.a; const char* const k = kStyle[R.style].name; if (R.up_way) return length(l) + " become: " + k; if (R.near_.old >= 0) for (const Guide& g : g_guides) if (g.index == R.near_.old) for (size_t i = 1; i < g.p.size(); ++i) l += flat(g.p[i - 1].data(), g.p[i].data()); return l > 0 ? "Click: these " + length(l) + " become " + k + ". Drag: only a part" : "Pick a kind of road, then click a road or drag along it"; } if (R.tool == Hand) return Z.ways.empty() ? R.near_.any() ? "Click: pick it. Pull: bend it. Double click: a new point" : "Click a road, or drag a square around some" : std::to_string(Z.ways.size()) + (Z.ways.size() > 1 ? " roads picked" : " road picked") + ". Page Up, Page Down: higher, lower. Delete: away"; return "Click a road, or drag a square. Hold Alt and drag: wipe away anything";
}
