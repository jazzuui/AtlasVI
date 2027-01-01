// way_ends.inl: the old stone bridges are for walking, and paths and sidewalks hold on to them. One that ends where the way over a bridge ends lies level with it and leaves it straight on. When the bridge is raised, turned or pushed, that end goes along, and the land with it.
// A path that runs over a bridge's whole way makes room for it: the piece in between goes, and under the bridge the land is again as it is beside it, so a stream runs on there. Streets are not for these bridges: they do not notice them.
constexpr float kWayReach = 3.2f, kWayFollow = 12; // so near to a bridge's end a road's end is pulled to it; so far it follows a bridge that it holds on to
void touch_things() { if (!g_stroke_things) g_stroke_things = g_things; g_things_new = true; }
bool bridge_near(const Thing& t, const std::vector<Bend>& p) { const Item* const m = old_bridge(t.model) ? item_of(t.model) : nullptr; if (!m || p.size() < 2) return false; for (const Dot& d : dots(p, 6)) if (flat(d.at, t.at) < m->hi[0] + 6) return true; return false; }
bool bridges_off(const std::vector<Bend>& p) // before a road is laid near one of them: the land there is only the user's own for a moment. false: none is near
{
    if (std::none_of(g_things.begin(), g_things.end(), [&](const Thing& t) { return bridge_near(t, p); })) return false; g_no_pads = true; fit_now(); return true;
}
void way_rest(float* at_) { if (const float z = rest_at(at_); std::fabs(at_[2] - z) > .6f && way_off(at_, nullptr)) at_[2] = z; } // a road up to a bridge that lies higher than the land is laid on the land first. Then its end goes up to the bridge, with the land under it (ways_meet)
bool bridge_takes(const Thing& t, std::vector<int>* ids) // a road that runs along its whole way makes room. ids: the roads that were just laid, and the pieces they are cut into
{
    const Item& m = *item_of(t.model); WayEnd a, b; way_end_of(t, m, false, a); way_end_of(t, m, true, b); bool any = false; const float half = flat(a.at, b.at) / 2, mid[2] = {(a.at[0] + b.at[0]) / 2, (a.at[1] + b.at[1]) / 2};
    const auto inside = [&](const Way& w) { for (const Dot& d : dots(w.p, 2)) { const float x = d.at[0] - mid[0], y = d.at[1] - mid[1]; if (std::fabs(x * b.out[0] + y * b.out[1]) > half + 2.2f || std::fabs(y * b.out[0] - x * b.out[1]) > 3.6f || std::fabs(d.at[2] - t.at[2]) > kPadMost) return false; } return true; };
    for (const int kind : {3, 2}) {
        const Only only_(kind); bool along = true; for (int i = 0; i < 5 && along; ++i) { const float k = static_cast<float>(i) / 4, x = a.at[0] + (b.at[0] - a.at[0]) * k, y = a.at[1] + (b.at[1] - a.at[1]) * k; const Near n = near_road(x, y, 3.2f, 0, false); along = n.way && std::hypot(n.at[0] - x, n.at[1] - y) < 3.2f && std::fabs(n.at[2] - t.at[2]) < kPadMost; } if (!along) continue;
        touch_roads(); for (const WayEnd* const e : {&a, &b}) { const Near n = near_road(e->at[0], e->at[1], 3.2f, 0, false); if (!n.way) continue; const size_t k = g_roads.ways.size(); split(n.way, n.seg, n.t); if (ids && g_roads.ways.size() > k && in_(*ids, n.way)) ids->push_back(g_roads.ways.back().id); }
        std::vector<int> gone; for (const Way& w : g_roads.ways) if (of_it(w) && inside(w)) gone.push_back(w.id); if (gone.empty()) continue; (void)heal(scars_of(strip_goes(gone)), true); /* the dam it lay on */ any = true; std::erase_if(g_roads.ways, [&](const Way& w) { return in_(gone, w.id); }); }
    if (any) { tidy(); if (ids) std::erase_if(*ids, [](int id) { return !way(id); }); } return any;
}
bool from_outside(const Node& q, const WayEnd& e) // do its roads come to the bridge, and not out from under it?
{
    bool any = false; for (const Way& w : g_roads.ways) for (const bool end : {false, true}) if ((end ? w.to : w.from) == q.id) { any = true; const std::vector<Dot> d = dots(w.p, 3); const Dot& o = end ? d[d.size() > 2 ? d.size() - 3 : 0] : d[std::min<size_t>(2, d.size() - 1)]; if ((o.at[0] - e.at[0]) * e.out[0] + (o.at[1] - e.at[1]) * e.out[1] <= -.5f) return false; } return any;
}
bool ways_meet(Thing& t, const Thing& was) // the ends of roads at its ends come to it, in place and height. was: how the bridge stood before; what held on to it there follows it
{
    const Item& m = *item_of(t.model); struct Pull { int node = 0; bool ahead = false, held = false; }; std::vector<Pull> l; const auto taken = [&](int id) { return std::any_of(l.begin(), l.end(), [&](const Pull& p) { return p.node == id; }); };
    for (const bool ahead : {false, true}) { WayEnd o; way_end_of(was, m, ahead, o); WayEnd e; way_end_of(t, m, ahead, e); if (flat(o.at, e.at) < kWayFollow) for (const Node& q : g_roads.nodes) if (!pad(q) && q.old < 0 && walked_node(q.id) && flat(q.at, o.at) < .25f && std::fabs(q.at[2] - o.at[2]) < 1 && arms(q.id) && !taken(q.id)) l.push_back({q.id, ahead, true}); }
    for (const bool ahead : {false, true}) { if (std::any_of(l.begin(), l.end(), [&](const Pull& p) { return p.ahead == ahead; })) continue; WayEnd e; way_end_of(t, m, ahead, e); Pull best; float d = kWayReach; for (const Node& q : g_roads.nodes) if (const float f = flat(q.at, e.at); f < d && !pad(q) && q.old < 0 && walked_node(q.id) && std::fabs(q.at[2] - e.at[2]) < kPadMost && !taken(q.id) && from_outside(q, e)) d = f, best = {q.id, ahead, false}; if (best.node) l.push_back(best); }
    if (l.empty()) return false; touch_roads(); touch_things(); t.loose = false;
    for (const Pull& h : l) {
        WayEnd e; way_end_of(t, m, h.ahead, e); const std::vector<int> ids = rise::at_point(h.node, 0); const bool land_ = std::all_of(ids.begin(), ids.end(), [](int id) { return rise::on_ground(id) && way(id)->look.sits != Through; }); const float want = e.at[2] - (way(ids.front())->look.foot ? kFootOver : 0.f);
        if (Node& q = *node(h.node); flat(q.at, e.at) > .01f) { const float over_ = q.at[2] - rest_at(q.at); q.at[0] = e.at[0]; q.at[1] = e.at[1]; q.at[2] = land_ ? rest_at(q.at) + (std::fabs(over_) < .6f ? over_ : 0) : want; for (const int id : ids) settle(*way(id)); if (land_) rise::follow(ids); if (R.fit) fit_ways(ids); }
        if (const float up = std::max(want - node(h.node)->at[2], -std::max(0.f, rise::point_up(h.node, 0, 0))); land_ && std::fabs(up) > .004f && (h.held || rise::point_up(h.node, 0, 0) != 0 || std::fabs(up) >= .6f)) { rise::start(ids); Roads base = g_roads; rise::end_by(h.node, up); rise::carry_land(base, ids); }
        if (std::fabs(want - node(h.node)->at[2]) > .004f) { node(h.node)->at[2] = want; for (const int id : ids) settle(*way(id)); if (R.fit) fit_ways(ids); } }
    t.up = t.at[2] - bridge_land(t, m, t.at[0], t.at[1]); if (std::fabs(t.up) < .004f) t.up = 0; return true;
}
void bridges_on(std::vector<int>& ids) // after a road was laid near one of them (bridges_off)
{
    for (size_t i = 0; i < g_things.size(); ++i) { Thing& t = g_things[i]; if (!old_bridge(t.model) || std::none_of(ids.begin(), ids.end(), [&](int id) { return way(id) && bridge_near(t, way(id)->p); })) continue; const Thing was = t; bridge_takes(t, &ids); ways_meet(t, was); } g_no_pads = false; fit_now();
}
struct Due { int i; Thing was; }; std::vector<Due> g_due; double g_due_at = -1e9; // the bridges that are moved in this step, and how they stood before it
void bridge_due(int i, const Thing& was) { if (old_bridge(was.model) && item_of(was.model) && std::none_of(g_due.begin(), g_due.end(), [&](const Due& d) { return d.i == i; })) g_due.push_back({i, was}); }
void bridges_due(bool done) // each time worked out afresh from how the roads and the land lay before this step: a key that is held down gives the same as one long press
{
    if (g_due.empty() || (!done && now() - g_due_at < 120)) return; g_due_at = now(); const std::vector<Due> l = g_due; if (done) g_due.clear(); if (g_stroke_roads) { land_back(); g_roads = *g_stroke_roads; }
    g_no_pads = true; fit_now(); for (const Due& d : l) if (d.i < static_cast<int>(g_things.size()) && g_things[static_cast<size_t>(d.i)].model == d.was.model) { Thing& t = g_things[static_cast<size_t>(d.i)]; bridge_takes(t, nullptr); ways_meet(t, d.was); } g_no_pads = false; fit_now(); g_things_new = true;
}
float bridge_may(const Thing& t, float by) // how much of that can it go up or down? The ends of its roads go no lower than they lay by themselves. Without a road: all of it
{
    if (!old_bridge(t.model) || !item_of(t.model)) return by; const Thing* was = &t; const Roads* r = &g_roads; for (const Due& d : g_due) if (d.i < static_cast<int>(g_things.size()) && &g_things[static_cast<size_t>(d.i)] == &t) { was = &d.was; if (g_stroke_roads) r = &*g_stroke_roads; } float low = -1e9f, high = 1e9f;
    for (const bool ahead : {false, true}) { WayEnd o; way_end_of(*was, *item_of(t.model), ahead, o); for (const Way& w : r->ways) if (w.look.walked() && w.look.sits != AsBridge && w.look.sits != Through) for (const bool end : {false, true}) { const Bend& b = end ? w.p.back() : w.p.front(); if (flat(b.at, o.at) > .25f || std::fabs(b.at[2] - o.at[2]) > 1) continue; low = std::max(low, -std::max(0.f, b.dam)); high = std::min(high, rise::kMost - b.dam); } }
    const float so_far = t.at[2] - was->at[2]; return std::clamp(by, std::min(low, high) - so_far, high - so_far);
}
