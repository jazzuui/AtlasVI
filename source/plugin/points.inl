// points.inl: the points of a road, one by one: picked with a click, moved, raised, added and taken out (the tool Bend)

struct { int node = 0, way = 0, point = -1, nth = -1; bool on = false; float up = 0; double at = 0; Roads base; bool fresh = false; double tap = -1e9; float tap_at[2]{}; } Pt; // on: being raised, every step starts again from base, where the point is the nth: the road may get more points on its way over a hill. fresh: the point in hand was made by this click; tap: when and where the road was last clicked
void point_drop() { Pt.node = Pt.way = 0; Pt.point = -1; }
float* point_at() // where the picked point is; none: nullptr. An end of a road is a node, all others are bends
{
    if (!R.on || R.tool != Move) return nullptr; if (Node* const n = node(Pt.node)) return n->at; Way* const w = way(Pt.way); return w && Pt.point > 0 && Pt.point + 1 < static_cast<int>(w->p.size()) ? w->p[static_cast<size_t>(Pt.point)].at : nullptr;
}
bool point_rises() { return point_at() && rises(Pt.node, Pt.way); }
bool point_ground() { return point_at() && !point_rises(); } // it takes the land along, or goes down into it (rise.inl)
bool point_sinks() { const Way* const w = way(Pt.way); return point_at() && !Pt.node && w && w->look.sits != AsBridge; } // a road on the ground can go down into it, deep enough it becomes a tunnel. Never up from it
float land_beside(const Way& w, size_t i); float land_beside() // how high the land lies where the picked point is, also once the road has been dug into it
{
    const Way* const w = way(Pt.way); return w && point_at() ? land_beside(*w, static_cast<size_t>(Pt.point)) : 0;
}
float land_beside(const Way& w_, size_t i)
{
    const Way* const w = &w_; const Bend& b = w_.p[i]; const float* const a = b.at; const float l = std::max(1e-4f, std::hypot(b.out[0], b.out[1])), r = w->look.width() / 2 + 14, x = -b.out[1] / l * r, y = b.out[0] / l * r; return std::max({water_top(a[0], a[1]), height(a[0], a[1]), (height(a[0] + x, a[1] + y) + height(a[0] - x, a[1] - y)) / 2});
}
float point_high() { const float* const a = point_at(); if (a && point_ground()) if (const float up = rise::point_up(Pt.node, Pt.way, Pt.point); up != 0) return up; if (a && point_sinks()) { const float z = a[2] - .2f - land_beside(); return z < -1.5f ? z : 0; } /* less than that is only the slope it lies on */ return a ? a[2] - std::max(water_top(a[0], a[1]), height(a[0], a[1])) : 0; }
void point_settled() // after it has moved: its roads run smoothly again and the land fits
{
    std::vector<int> ids; for (Way& w : g_roads.ways) if (Pt.node ? w.from == Pt.node || w.to == Pt.node : w.id == Pt.way) { settle(w); ids.push_back(w.id); } if (!R.fit) return; if (const Node* const n = node(Pt.node); n && pad(*n)) fit_ring(*n); fit_ways(ids);
}
void point_done() { if (!Pt.on) return; Pt.on = false; if (Pt.up == 0) { if (g_stroke_roads) g_roads = *g_stroke_roads; g_stroke_roads.reset(); g_stroke.clear(); return; } Pt.up = 0; end_stroke(); }
void grab_down() // the wheel, or a key, while the button is still down on a point of a road on the ground: from now on it is a picked point, and stays as high as that puts it
{
    if (R.moved) { road_let_go(); return; } const bool fresh = Pt.fresh; Pt.fresh = false; R.grab_node = R.grab_way = 0; R.grab_point = -1; if (fresh) { end_stroke(); return; } if (g_stroke_roads) g_roads = *g_stroke_roads; g_stroke_roads.reset();
}
void to_ground(); std::string rise_why(int why, bool tube); // pick.inl
void point_with_land(const std::vector<int>& ids) // a point of roads on the ground goes up with the land under it, or down into the land. Pt.up: so far, from where it lay when this began
{
    const float* const a = point_at(); const float up = rise::point_up(Pt.node, Pt.way, Pt.point), asked = Pt.up; const bool sea = height(a[0], a[1]) < waterline(a[0], a[1]) + .3f, end_ = Pt.node && arms(Pt.node) < 2; const float low = std::min(0.f, sea || end_ ? -std::max(0.f, up) : std::min(-up, rise::kLowest - a[2])), most = std::max(0.f, std::min(rise::kMost - up, kLandTop - 15 - a[2]));
    Pt.up = std::clamp(Pt.up, low, most); if (std::fabs(Pt.up) < .004f) Pt.up = 0; if (Pt.up != 0) { rise::point_by(Pt.node, Pt.way, Pt.point, Pt.up); rise::carry_land(Pt.base, ids); } const bool tube_ = std::any_of(ids.begin(), ids.end(), [](int id) { return has_tunnel(*way(id)); });
    const std::string why = asked > Pt.up + .004f ? rise_why(rise::Top, tube_) : asked >= Pt.up - .004f ? "" : end_ && !sea ? "   The end of a road stays on the land. Pick a point in the middle" : rise_why(rise::Sea, tube_); say(std::string(Pt.up > 0 ? "+" : "") + length(Pt.up) + (tube_ ? "   Tunnel" : "") + why, Pt.up == 0 && !why.empty() ? kDim : kAccent, why.empty() ? 2 : 4);
}
void point_lift(float d) // many small steps are one step back
{
    if (!point_at()) { say("Click a point of a road first", kDim); return; } if (const Node* const n = node(Pt.node); n && n->old >= 0) { say("This end lies on one of the island's own roads: its height stays", kDim); return; } if (const Node* const n = node(Pt.node); n && held_end(*n)) { say("This end holds on to the bridge. Raise the bridge: on the page Library, pick it with the Hand", kDim, 4); return; } const bool land_ = point_ground(); if (land_ && (R.grab_node || R.grab_way)) grab_down(); if (!point_at()) return; const std::vector<int> ids = land_ ? rise::at_point(Pt.node, Pt.way) : std::vector<int>{}; if (std::any_of(ids.begin(), ids.end(), [](int id) { return !rise::on_ground(id); })) { say("Pick On the ground or Bridge for it first", kDim); return; }
    if (land_ && !Pt.on && d > 0 && !Pt.node && rise::in_hill(*way(Pt.way)) && land_beside() - point_at()[2] > 1.5f) { to_ground(); return; } // in a hill, and nobody knows from where it came: it comes out on top of it at once
    if (!Pt.on) { done_moving(); end_stroke(); touch_roads(); if (land_) rise::start(ids); Pt.base = g_roads; Pt.nth = Pt.point; Pt.up = 0; Pt.on = true; } else { land_back(); g_roads = Pt.base; Pt.point = Pt.nth; if (!point_at()) { point_done(); point_drop(); return; } }
    const float sky = std::clamp(kLandTop - point_at()[2], 0.f, 120.f); /* no point above the highest land there can be */ const bool top_ = sky < 120 && Pt.up + d > sky + .004f; Pt.up = std::clamp(Pt.up + d, -60.f, sky); if (std::fabs(Pt.up) < .01f) Pt.up = 0; Pt.at = now(); if (land_) { point_with_land(ids); return; } if (const float low = std::min(0.f, floor_at(point_at()) - point_at()[2]); Pt.up < low) Pt.up = low; if (Pt.up != 0) { point_at()[2] += Pt.up; point_settled(); } say(std::string(Pt.up > 0 ? "+" : "") + length(Pt.up) + (top_ ? rise_why(rise::Top, false) : ""), kAccent, top_ ? 4 : 2);
}
void things_down(); void act(int id);
bool roads_back() // the picked roads that were raised or sunk lie where they did at first, and so does the land. True: that was all there was to do
{
    std::vector<int> l; bool any = false; for (const int id : Z.ways) if (!rises(0, id) && rise::on_ground(id)) l.push_back(id), any |= rise::any_dam(way(id)->p); if (!any) return false; end_stroke(); touch_roads(); rise::start(l); std::erase_if(l, [](int id) { return !rise::any_dam(way(id)->p); }); Roads was = g_roads; for (const int id : Z.ways) if (rises(0, id)) rise::bridges.push_back(id); any = rise::back(l); rise::bridges.clear(); if (!any) { g_roads = *g_stroke_roads; g_stroke_roads.reset(); return false; }
    rise::carry(was, l); std::vector<int> clear_; for (const int id : l) if (!rise::in_hill(*way(id))) clear_.push_back(id); rise::beds(was, clear_); if (std::any_of(Z.ways.begin(), Z.ways.end(), [](int id) { return !rises(0, id) && rise::in_hill(*way(id)); })) return false; /* somebody built a hill there meanwhile: it comes out on top of it in the same step */ end_stroke(); say("On the ground", kAccent); return true;
}
void to_ground() // the key "Put on the ground": the picked point, the picked roads, the road one is about to draw, or the picked things
{
    if (L.on) { things_down(); return; } if (!R.on) { say("Pick a road first", kDim); return; }
    if (R.tool == Move) {
        done_moving(); float* const a = point_at(); if (!a) { say("Click a point of a road first", kDim); return; } if (const Node* const n = node(Pt.node); n && n->old >= 0) { say("This end lies on one of the island's own roads: its height stays", kDim); return; } if (const Node* const n = node(Pt.node); n && held_end(*n)) { say("This end holds on to the bridge. Raise the bridge: on the page Library, pick it with the Hand", kDim, 4); return; }
        if (point_ground()) if (const float up = rise::point_up(Pt.node, Pt.way, Pt.point); up != 0) { end_stroke(); touch_roads(); const std::vector<int> ids = rise::at_point(Pt.node, Pt.way); rise::start(ids); Roads was = g_roads; rise::point_by(Pt.node, Pt.way, Pt.point, -rise::point_up(Pt.node, Pt.way, Pt.point)); rise::carry_land(was, ids); end_stroke(); say("On the ground", kAccent); return; }
        if (point_sinks() && point_high() < -.3f) { end_stroke(); touch_roads(); a[2] = std::max(land_beside() + .2f, rest_at(a)); point_settled(); end_stroke(); say("On the ground", kAccent); return; }
        if (!point_rises() || std::fabs(a[2] - rest_at(a)) < .05f) { say("It lies on the ground already", kDim); return; } end_stroke(); touch_roads(); a[2] = rest_at(a); point_settled(); end_stroke(); say("On the ground", kAccent); return; }
    if (R.tool == Hand) { done_moving(); std::erase_if(Z.ways, [](int id) { return !way(id); }); if (Z.ways.empty()) { say("Click a road first", kDim); return; } if (std::any_of(Z.ways.begin(), Z.ways.end(), [](int id) { return way(id)->look.sits == Through; })) { sit(OnGround); say("On the ground", kAccent); return; } if (roads_back() && std::none_of(Z.ways.begin(), Z.ways.end(), [](int id) { return rises(0, id); })) return; if (std::none_of(Z.ways.begin(), Z.ways.end(), [](int id) { return rises(0, id); })) { std::vector<int> up_; for (const int id : Z.ways) { const Way& w = *way(id); bool low_ = false; for (size_t i = 1; i + 1 < w.p.size(); ++i) low_ |= land_beside(w, i) - w.p[i].at[2] > 1.5f; for (const Dot& d : dots(w.p, 4)) low_ |= height(d.at[0], d.at[1]) - d.at[2] > 1.5f; if (low_) up_.push_back(id); } if (!up_.empty()) { if (!g_stroke_roads) end_stroke(), touch_roads();
        std::vector<int> ends; for (const int id : up_) for (const int n : {way(id)->from, way(id)->to}) if (Node* const q = node(n); q && !held_end(*q) && height(q->at[0], q->at[1]) - q->at[2] > 1.5f) { q->at[2] = rest_at(q->at); ends.push_back(n); } // a hill was built over its end
        for (const int id : up_) { Way& w = *way(id); for (size_t i = 1; i + 1 < w.p.size(); ++i) w.p[i].at[2] = std::max(w.p[i].at[2], land_beside(w, i) + .2f); settle(w, true); } for (Way& w : g_roads.ways) if (!in_(up_, w.id) && (in_(ends, w.from) || in_(ends, w.to))) settle(w); if (R.fit) { for (const int n : ends) if (pad(*node(n))) fit_ring(*node(n)); fit_ways(up_); } end_stroke(); say("On the ground", kAccent); return; } end_stroke(); say("It lies on the ground already", kDim); return; } }
    act(IdSits); say(R.tool == Hand ? "On the ground" : "The next road lies on the ground", kAccent);
}
std::vector<int> come_up(const std::vector<int>& ids) // these roads come up out of the land or the waves, with their ends and the roads that meet them there. The answer: the roundabouts that came along
{
    float hold[2]{}; const float* const pick_ = Pt.way ? point_at() : nullptr; if (pick_) std::memcpy(hold, pick_, 8); std::vector<int> rings; for (const int id : ids) for (const int n : {way(id)->from, way(id)->to}) if (Node* const q = node(n); q && q->old < 0 && (way(id)->look.sits == AsBridge || height(q->at[0], q->at[1]) < waterline(q->at[0], q->at[1])) && q->at[2] < floor_at(q->at)) { q->at[2] = floor_at(q->at); if (pad(*q) && !in_(rings, n)) rings.push_back(n); }
    for (Way& w : g_roads.ways) { const bool mine = in_(ids, w.id); bool near_ = mine; for (const int id : ids) { const Way& q = *way(id); for (const int a : {w.from, w.to}) near_ |= a == q.from || a == q.to; } if (near_) settle(w, false, mine); }
    if (const Way* const w = pick_ ? way(Pt.way) : nullptr) { float best = 9e9f; for (size_t i = 1; i + 1 < w->p.size(); ++i) if (const float d = std::hypot(w->p[i].at[0] - hold[0], w->p[i].at[1] - hold[1]); d < best) { best = d; Pt.point = static_cast<int>(i); } } // new points came before it: the same one stays picked
    return rings;
}
void bridges_up() // before a step is kept: the bridges that changed in it don't go under the land, and no road that changed lies in the waves
{
    std::vector<int> ids; for (const Way& w : g_roads.ways) { if (w.look.sits == ByHeight) continue; const Way* was = nullptr; for (const Way& q : g_stroke_roads->ways) if (q.id == w.id) was = &q; if (was && was->look.sits == w.look.sits && was->p.size() == w.p.size() && std::memcmp(was->p.data(), w.p.data(), w.p.size() * sizeof(Bend)) == 0) continue; if (w.look.sits == AsBridge ? under_land(w) : in_waves(w)) ids.push_back(w.id); }
    if (ids.empty()) return; const std::vector<int> rings = come_up(ids); if (R.fit) { for (const int n : rings) fit_ring(*node(n)); fit_ways(ids); }
}
bool same_road(const Way& a, const Way& b);
void give_back() // where two beds meet, the lower one has the land. When that road goes away, or lies elsewhere now, the ones it lay beside get their land back
{
    if (!R.fit) return; std::vector<std::array<float, 3>> was; float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; const auto add = [&](const float* at, float half) { was.push_back({at[0], at[1], half}); x0 = std::min(x0, at[0] - half); y0 = std::min(y0, at[1] - half); x1 = std::max(x1, at[0] + half); y1 = std::max(y1, at[1] + half); };
    const auto as_was = [](const Way& a, const Way& b) { bool same = a.p.size() == b.p.size() && a.parts.size() == b.parts.size() && same_road(a, b) && std::memcmp(a.p.data(), b.p.data(), a.p.size() * sizeof(Bend)) == 0; for (size_t i = 0; same && i < a.parts.size(); ++i) same = a.parts[i].kind == b.parts[i].kind && a.parts[i].until == b.parts[i].until; return same; };
    std::vector<int> ids; for (const Way& o : g_stroke_roads->ways) { const Way* const n = way(o.id); if (n && as_was(o, *n)) continue; for (const Dot& d : dots(o.p, 4)) add(d.at, o.look.width() / 2 + 3.5f); }
    for (const Node& o : g_stroke_roads->nodes) if (pad(o)) { const Node* const n = node(o.id); if (!n || n->ring != o.ring || n->turn != o.turn || n->radius != o.radius || n->lanes != o.lanes || n->at[0] != o.at[0] || n->at[1] != o.at[1] || n->at[2] != o.at[2]) add(o.at, pad_half(o) + 4); } if (was.empty()) return;
    for (const Way& w : g_roads.ways) { if (w.look.sits == AsBridge) continue; /* no land carries it */ const float half = w.look.width() / 2 + 1.5f; for (const Dot& d : dots(w.p, 4)) { if (d.at[0] + half < x0 || d.at[0] - half > x1 || d.at[1] + half < y0 || d.at[1] - half > y1) continue; if (std::any_of(was.begin(), was.end(), [&](const auto& q) { return std::hypot(q[0] - d.at[0], q[1] - d.at[1]) < q[2] + half; })) { ids.push_back(w.id); break; } } }
    const KeepRuns keep; for (const int id : ids) fit_way(*way(id), true);
}
void parts_again() // the land under these roads has changed in this step: where they need a bridge now, and where not any more. A tunnel begins or ends only when its road is touched
{
    std::vector<int> fit; const auto tube_ = [](const Way& w) { return std::any_of(w.parts.begin(), w.parts.end(), [](const Stretch& q) { return q.kind == 2; }); };
    for (size_t i = 0; i < g_roads.ways.size(); ++i) {
        const Way& w = g_roads.ways[i]; if (w.look.sits == ByHeight || tube_(w)) continue; const std::vector<Dot> d = dots(w.p, 8); if (std::none_of(d.begin(), d.end(), [](const Dot& e) { return g_stroke.count(key(down(static_cast<int>(std::floor(e.at[0]))), down(static_cast<int>(std::floor(e.at[1]))))) != 0; })) continue;
        Way z = w; find_parts(z); if (tube_(z)) continue; const float far_ = w.look.sits == OnGround ? 8 / std::max(1.f, d.back().s) : 1e-4f; bool same_ = z.parts.size() == w.parts.size(); for (size_t k = 0; same_ && k < z.parts.size(); ++k) same_ = z.parts[k].kind == w.parts[k].kind && std::fabs(z.parts[k].until - w.parts[k].until) < far_; if (same_) continue; /* a road on the ground: the land was brought along to just where its parts end, so they don't wander off by a step */ touch_roads(); g_roads.ways[i].parts = std::move(z.parts); if (w.look.sits == OnGround && R.fit) fit.push_back(w.id); }
    const KeepRuns keep; for (const int id : fit) fit_way(*way(id)); // where a bridge became a road on the ground the land has to carry it
}
bool same_road(const Way& a, const Way& b) { const Look &p = a.look, &q = b.look; return p.there == q.there && p.back == q.back && p.lane == q.lane && p.mid == q.mid && p.shoulder == q.shoulder && p.surface == q.surface && p.traffic == q.traffic && p.sits == q.sits && p.round == q.round && p.walk == q.walk && p.tall == q.tall && p.pier == q.pier && p.stout == q.stout && p.apart == q.apart && p.walks == q.walks && (!p.walks || p.walk_wide == q.walk_wide); }
void point_remove()
{
    point_done(); if (!point_at()) { say("Click a point of a road first", kDim); return; } end_stroke(); std::vector<int> ids; const auto gone = [&](const char* what) { std::erase_if(ids, [](int id) { return !way(id); }); for (const int id : ids) settle(*way(id)); rise::follow(ids); if (R.fit) fit_ways(ids); point_drop(); R.near_ = {}; end_stroke(); say(what); };
    if (!Pt.node) { touch_roads(); Way& w = *way(Pt.way); w.p.erase(w.p.begin() + Pt.point); ids.push_back(w.id); gone("Point removed"); return; }
    const int n = Pt.node; if (node(n)->ring) { say("That is a roundabout: the tool Remove takes it away", kDim); return; } int ends = 0; for (const Way& w : g_roads.ways) for (const int e : {w.from, w.to}) if (e == n) { ++ends; if (!in_(ids, w.id)) ids.push_back(w.id); }
    if (node(n)->turn > 0) { touch_roads(); node(n)->turn = 0; node(n)->dam = 0; gone("Turning circle removed"); return; }
    if (ends == 1) { // the end of a road: it ends one point earlier
        touch_roads(); Way& w = *way(ids[0]); if (w.p.size() < 3) { roads_away({w.id}); gone("Road removed"); return; }
        const bool last = w.to == n; if (last) w.p.pop_back(); else w.p.erase(w.p.begin()); const Bend e = last ? w.p.back() : w.p.front(); const int id = w.id, k = add_node(e.at); Way& z = *way(id); (last ? z.to : z.from) = k; tidy(); gone("Point removed"); return;
    }
    if (ends != 2 || ids.size() != 2) { say("Roads meet here: remove one of the roads instead", kDim); return; }
    Way a = *way(ids[0]), b = *way(ids[1]); if ((a.to == n) != (b.from == n)) turn_round(b); if (!same_road(a, b)) { say("Two kinds of road meet here: this point stays", kDim); return; }
    if (a.to != n) std::swap(a, b); touch_roads(); const bool loop = a.from == b.to; if (loop && a.p.size() + b.p.size() < 6) { g_stroke_roads.reset(); say("The road needs this point", kDim); return; }
    a.p.pop_back(); a.p.insert(a.p.end(), b.p.begin() + 1, b.p.end()); a.to = b.to; a.told &= b.told; a.replaces.insert(a.replaces.end(), b.replaces.begin(), b.replaces.end()); *way(a.id) = a; std::erase_if(g_roads.ways, [&](const Way& q) { return q.id == b.id; }); tidy(); ids = {a.id}; gone("Point removed: one road now");
}
void point_take(int node_, int way_, int k, bool fresh) { Pt.node = node_; Pt.way = way_; Pt.point = k; Pt.fresh = fresh; }
bool point_kept() // a click without a pull. On a point: it is picked. On the road: the second one in a row makes a point there
{
    if (!Pt.fresh) return false; const double t = now(); const bool twice = t - Pt.tap < 450 && std::hypot(E.at[0] - Pt.tap_at[0], E.at[1] - Pt.tap_at[1]) < 6; Pt.tap = twice ? -1e9 : t; Pt.tap_at[0] = E.at[0]; Pt.tap_at[1] = E.at[1]; Pt.fresh = false; if (!twice) { point_drop(); return false; }
    end_stroke(); say("A new point: drag it, or raise it with the wheel", kAccent); return true;
}
const float* point_seen() { return point_at(); }
bool point_of(const Way& w) { return R.tool == Move && ((Pt.way && Pt.way == w.id) || (Pt.node && (w.from == Pt.node || w.to == Pt.node))); } // is the picked point one of this road?
int g_hand_way = 0; // the road that was pressed on
bool hand_tool() { return R.on && (R.tool == Hand || R.tool == Move); }
void hand_press() // the hand comes down: on a road it takes that very place, beside it (or with Shift) it picks whole roads
{
    const Near n = E.held[VK_SHIFT] ? Near{} : near_seen(E.mx, E.my, 14 * std::max(.6f, g_view_h / 1080), true); done_moving(); g_hand_way = n.way; g_press[0] = E.mx; g_press[1] = E.my; if (n.any()) { R.tool = Move; return; } R.tool = Hand; point_drop();
}
void hand_let_go() // a click without a pull on a road: the whole road is picked. On a point, or pulled: that point stays in the hand
{
    g_press[0] = -1; if (point_at()) { Z.ways.clear(); return; } const int id = g_hand_way; g_hand_way = 0; R.tool = Hand; Z.ways.clear(); if (way(id)) Z.ways.push_back(id);
}
