// upgrade.inl: a road, or a part of it, becomes another kind of road. The island's own roads too: they first become roads one can edit, exactly where they lie. No drawing on the screen here.

struct Section { int way; float a, b; bool forward; }; // from a to b metres along a road; forward: the way one went
void where(const std::vector<Bend>& p, float s, int* seg, float* t)
{
    const std::vector<Dot> d = dots(p, 3); *seg = 0; *t = 0; if (d.size() < 2) return; size_t i = 0; while (i + 2 < d.size() && d[i + 1].s < s) ++i; float at_[3], q; place(d, i, std::clamp((s - d[i].s) / std::max(.01f, d[i + 1].s - d[i].s), 0.f, 1.f), at_, &q, seg, t);
}
std::vector<Bend> piece(const std::vector<Bend>& p, float a, float b) // the same line between two places, to look at
{
    const auto cut = [](std::vector<Bend> q, float s, bool head) { int seg; float t; where(q, s, &seg, &t); const size_t k = static_cast<size_t>(seg); const Bend x = q[k], y = q[k + 1]; Bend m, x2 = x, y2 = y;
        for (int i = 0; i < 3; ++i) { const float p0 = x.at[i], p1 = p0 + x.out[i], p3 = y.at[i], p2 = p3 + y.in[i], q0 = p0 + (p1 - p0) * t, q1 = p1 + (p2 - p1) * t, q2 = p2 + (p3 - p2) * t, r0 = q0 + (q1 - q0) * t, r1 = q1 + (q2 - q1) * t, c = r0 + (r1 - r0) * t; m.at[i] = c; m.in[i] = r0 - c; m.out[i] = r1 - c; x2.out[i] = q0 - p0; y2.in[i] = q2 - p3; } m.straight = x.straight && y.straight;
        std::vector<Bend> o; if (head) { o.assign(q.begin(), q.begin() + seg); o.push_back(x2); o.push_back(m); } else { o.push_back(m); o.push_back(y2); o.insert(o.end(), q.begin() + seg + 2, q.end()); } return o; };
    std::vector<Bend> o = cut(p, b, true); return a > .5f ? cut(o, a, false) : o;
}
// from one place on the roads to another along them, the shortest way; empty = no way there
std::vector<Section> stretch(int from, float sa, int to, float sb)
{
    const Way *a = way(from), *b = way(to); if (!a || !b) return {}; if (from == to) return {{from, std::min(sa, sb), std::max(sa, sb), sa <= sb}};
    struct Stop { int id; float d; int by; bool done; }; std::vector<Stop> n; for (const Node& q : g_roads.nodes) n.push_back({q.id, 9e9f, 0, false}); const auto at_ = [&](int id) -> Stop* { for (Stop& q : n) if (q.id == id) return &q; return nullptr; }; std::vector<float> len; for (const Way& w : g_roads.ways) len.push_back(long_(w));
    const float la = long_(*a), lb = long_(*b); if (Stop* q = at_(a->from)) { q->d = sa; q->by = from; } if (Stop* q = at_(a->to); q && la - sa < q->d) { q->d = la - sa; q->by = from; }
    for (;;) { Stop* m = nullptr; for (Stop& q : n) if (!q.done && q.d < 8e9f && (!m || q.d < m->d)) m = &q; if (!m) break; m->done = true; for (size_t i = 0; i < g_roads.ways.size(); ++i) { const Way& w = g_roads.ways[i]; if (w.id == from || w.id == to || (w.from != m->id && w.to != m->id)) continue; Stop* q = at_(w.from == m->id ? w.to : w.from); if (q && !q->done && m->d + len[i] < q->d) { q->d = m->d + len[i]; q->by = w.id; } } }
    const Stop *e0 = at_(b->from), *e1 = at_(b->to); const float d0 = e0 ? e0->d + sb : 9e9f, d1 = e1 ? e1->d + lb - sb : 9e9f; if (std::min(d0, d1) > 8e9f) return {}; const bool f = d0 <= d1; std::vector<Section> o{{to, f ? 0 : sb, f ? sb : lb, f}}; int id = f ? b->from : b->to;
    for (size_t k = 0; k < n.size() + 1; ++k) { const Stop* q = at_(id); if (!q) return {}; if (q->by == from) { const bool out = id == a->to && std::fabs(q->d - (la - sa)) < .01f; o.push_back({from, out ? sa : 0, out ? la : sa, out}); std::reverse(o.begin(), o.end()); return o; } const Way* w = way(q->by); if (!w) return {}; const bool fw = w->to == id; o.push_back({w->id, 0, long_(*w), fw}); id = fw ? w->from : w->to; }
    return {};
}
bool same_look(const Look& a, const Look& b) { return a.there == b.there && a.back == b.back && std::fabs(a.lane - b.lane) < .01f && std::fabs(a.mid - b.mid) < .01f && std::fabs(a.shoulder - b.shoulder) < .01f && a.surface == b.surface && a.traffic == b.traffic && a.sits == b.sits && a.round == b.round && a.walk == b.walk && a.lamps == b.lamps && a.tall == b.tall && a.pier == b.pier && a.stout == b.stout && a.apart == b.apart; }
void weld(int id) // two pieces of the same kind that only a cut has parted are one road again
{
    const Node* const n = node(id); if (!n || pad(*n) || n->old >= 0 || arms(id) != 2) return; Way *a = nullptr, *b = nullptr; for (Way& w : g_roads.ways) { if (w.to == id) a = &w; if (w.from == id) b = &w; }
    if (!a || !b || a == b || !same_look(a->look, b->look) || a->style != b->style || a->replaces != b->replaces || a->from == b->to) return; const float *u = a->p.back().in, *v = b->p.front().out; const float l = std::hypot(u[0], u[1]) * std::hypot(v[0], v[1]); if (l < 1e-3f || (u[0] * v[0] + u[1] * v[1]) / l > -.999f) return; // only where the line goes straight on
    std::memcpy(a->p.back().out, v, 12); a->p.insert(a->p.end(), b->p.begin() + 1, b->p.end()); a->to = b->to; const int gone = b->id, stays = a->id; std::erase_if(g_roads.ways, [&](const Way& w) { return w.id == gone; }); find_parts(*way(stays)); tidy();
}
void turn_round(Way& w) { std::swap(w.from, w.to); std::reverse(w.p.begin(), w.p.end()); for (Bend& b : w.p) for (int i = 0; i < 3; ++i) std::swap(b.in[i], b.out[i]); std::swap(w.look.there, w.look.back); w.look.walks = (w.look.walks & 1) << 1 | (w.look.walks & 2) >> 1; find_parts(w); }
float upgrade(const std::vector<Section>& all, const Look& look, const char* style, bool fit) // how many metres have changed
{
    float done = 0; std::vector<int> mine, ends;
    for (const Section& q : all) {
        Way* w = way(q.way); if (!w) continue; const float len = long_(*w); float a = q.a < 8 ? 0 : q.a, b = len - q.b < 8 ? len : q.b; if (b - a < 1) continue; int id = q.way, seg; float t; // a rest of less than 8 m is not worth a piece of its own
        if (b < len) { where(w->p, b, &seg, &t); split(id, seg, t); } if (a > 0) { where(way(id)->p, a, &seg, &t); const size_t n = g_roads.ways.size(); split(id, seg, t); if (g_roads.ways.size() > n) id = g_roads.ways.back().id; }
        w = way(id); if (look.back == 0 && !q.forward) turn_round(*w); { const Look was_ = w->look; w->look = look; w->look.sits = was_.sits; w->look.round = was_.round; w->look.walk = was_.walk; w->look.lamps = was_.lamps; w->look.tall = was_.tall; w->look.pier = was_.pier; w->look.stout = was_.stout; w->look.apart = was_.apart; } w->style = style; find_parts(*w); done += b - a; mine.push_back(id); ends.push_back(w->from); ends.push_back(w->to);
    }
    if (fit) rise::follow(mine), fit_ways({mine.begin(), mine.end()}); for (const int id : ends) weld(id); return done;
}
Look look_of(float width) // an old road only knows how wide it is
{
    Look l; if (width >= 15) { l.there = l.back = 2; l.lane = 3.5f; l.mid = 1; } else { l.lane = std::min(3.2f, width * .42f); l.mid = 0; } l.shoulder = std::max(0.f, (width - static_cast<float>(l.there + l.back) * l.lane - l.mid) / 2); return l;
}
int wake_old(int index) // an old road becomes one that can be edited; it says which one it stands for
{
    const Guide* g = nullptr; for (const Guide& q : g_guides) if (q.index == index) g = &q; if (!g || g->p.size() < 2 || !old_there(index)) return 0; const auto& p = g->p; const size_t n = p.size(); std::vector<float> s(n); for (size_t i = 1; i < n; ++i) s[i] = s[i - 1] + flat(p[i - 1].data(), p[i].data()); if (s.back() < 10) return 0;
    const auto dir = [&](size_t i, float* o) { const auto &a = p[i ? i - 1 : 0], &b = p[std::min(i + 1, n - 1)]; const float l = std::max(1e-3f, flat(a.data(), b.data())); for (size_t k = 0; k < 3; ++k) o[k] = (b[k] - a[k]) / l; };
    const auto join = [&](size_t i, size_t j, Bend& a, Bend& b) { float u[3], v[3]; dir(i, u); dir(j, v); const float l = (s[j] - s[i]) / 3; for (int k = 0; k < 3; ++k) { a.out[k] = u[k] * l; b.in[k] = -v[k] * l; } };
    std::vector<size_t> at_{0, n - 1}; for (size_t k = 0; k + 1 < at_.size();) { // as few points as possible, never more than a hand's breadth (30 cm) off the old line
        const size_t i = at_[k], j = at_[k + 1]; Bend a, b; std::memcpy(a.at, p[i].data(), 12); std::memcpy(b.at, p[j].data(), 12); join(i, j, a, b); float worst = 0; for (size_t m = i + 1; m < j; ++m) { float t = (s[m] - s[i]) / (s[j] - s[i]), best = 9e9f; for (const float dt : {-.02f, -.01f, 0.f, .01f, .02f}) { float c[3]; curve(a, b, std::clamp(t + dt, 0.f, 1.f), c); best = std::min(best, std::hypot(c[0] - p[m][0], c[1] - p[m][1], c[2] - p[m][2])); } worst = std::max(worst, best); }
        if (worst > .3f && j - i > 1) at_.insert(at_.begin() + static_cast<std::ptrdiff_t>(k) + 1, (i + j) / 2); else ++k; }
    Way w; w.told = false; /* the land was made for it long ago */ w.id = g_roads.next++; w.look = look_of(g->width); w.style = g->width >= 15 ? "Main road" : "Street"; w.replaces = {index}; for (const size_t i : at_) { Bend b; std::memcpy(b.at, p[i].data(), 12); w.p.push_back(b); } for (size_t k = 0; k + 1 < at_.size(); ++k) join(at_[k], at_[k + 1], w.p[k], w.p[k + 1]);
    const auto end = [&](const float* a) { int id = 0; for (const Node& q : g_roads.nodes) if (!q.ring && flat(q.at, a) < 2 && std::fabs(q.at[2] - a[2]) < 2) id = q.id; if (!id) id = add_node(a); Node* q = node(id); q->old = -1; for (const Guide& o : g_guides) if (o.index != index && old_there(o.index) && (flat(o.p.front().data(), a) < 2 || flat(o.p.back().data(), a) < 2)) q->old = o.index; return id; };
    w.from = end(p.front().data()); w.to = end(p.back().data()); std::memcpy(w.p.front().at, node(w.from)->at, 12); std::memcpy(w.p.back().at, node(w.to)->at, 12); find_parts(w); const int id = w.id, first = w.from, last = w.to; g_roads.ways.push_back(std::move(w));
    // roads that met it before now meet the new one
    for (const Node& q : std::vector<Node>(g_roads.nodes)) if (q.old == index && q.id != first && q.id != last) { int best = 0, seg = 0; float t = 0, near_ = 30; for (const Way& r : g_roads.ways) if (std::find(r.replaces.begin(), r.replaces.end(), index) != r.replaces.end()) for (const Dot& e : dots(r.p, 2)) if (flat(e.at, q.at) < near_) { near_ = flat(e.at, q.at); best = r.id; seg = e.seg; t = e.t; } if (!best) continue; const int keep = split(best, seg, t); node(q.id)->old = -1; meet(q.id, keep); }
    return id;
}
