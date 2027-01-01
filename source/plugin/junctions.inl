// junctions.inl: roads that meet become a junction: finding where they cross, cutting both there, one common point. No drawing on the screen here.

struct Cross { int way = 0, old = -1; float at[3]{}, s = 0; int seg = 0; float t = 0, s2 = 0; int seg2 = 0; float t2 = 0; }; // on the road itself (s, seg, t) and on the other one (s2, seg2, t2)
bool pieces_cross(const float* a, const float* b, const float* c, const float* d, float least, float* u, float* v) // least: the smallest sine of the angle; roads that nearly run along each other do not cross
{
    const float rx = b[0] - a[0], ry = b[1] - a[1], sx = d[0] - c[0], sy = d[1] - c[1], k = rx * sy - ry * sx, l = std::hypot(rx, ry) * std::hypot(sx, sy); if (l < 1e-6f || std::fabs(k) < least * l) return false;
    *u = ((c[0] - a[0]) * sy - (c[1] - a[1]) * sx) / k; *v = ((c[0] - a[0]) * ry - (c[1] - a[1]) * rx) / k; return *u >= 0 && *u <= 1 && *v >= 0 && *v <= 1;
}
void place(const std::vector<Dot>& d, size_t i, float u, float* at_, float* s, int* seg, float* t)
{
    const Dot &a = d[i], &b = d[i + 1]; const float t0 = a.seg == b.seg ? a.t : 0; *seg = b.seg; *t = t0 + (b.t - t0) * u; *s = a.s + (b.s - a.s) * u; for (int k = 0; k < 3; ++k) at_[k] = a.at[k] + (b.at[k] - a.at[k]) * u;
}
struct Span { float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; void add(float x, float y) { x0 = std::min(x0, x); y0 = std::min(y0, y); x1 = std::max(x1, x); y1 = std::max(y1, y); } bool meets(const Span& o) const { return x0 <= o.x1 && o.x0 <= x1 && y0 <= o.y1 && o.y0 <= y1; } };
// every place where a line crosses a road at the same height, in the order one meets them. Beside a point the two share already there is none
std::vector<Cross> crossings(const std::vector<Bend>& p, int self, int from, int to, bool olds)
{
    std::vector<Cross> o; const std::vector<Dot> d = dots(p, 3); if (d.size() < 2) return o; Span me; for (const Dot& e : d) me.add(e.at[0], e.at[1]);
    for (const Way& w : g_roads.ways) {
        if (w.id == self || !of_it(w)) continue; Span q; for (const Bend& b : w.p) { q.add(b.at[0], b.at[1]); q.add(b.at[0] + b.in[0], b.at[1] + b.in[1]); q.add(b.at[0] + b.out[0], b.at[1] + b.out[1]); } if (!me.meets(q)) continue;
        const auto shared = [&](const float* a) { for (const int n : {w.from, w.to}) if (n && (n == from || n == to)) if (const Node* m = node(n); m && flat(m->at, a) < (m->ring ? m->radius + 8 : std::max(14.f, m->turn + 8))) return true; return false; };
        const std::vector<Dot> e = dots(w.p, 3); for (size_t i = 0; i + 1 < d.size(); ++i) for (size_t j = 0; j + 1 < e.size(); ++j) { float u, v;
            if (std::fabs(d[i].at[0] - e[j].at[0]) > 8 || std::fabs(d[i].at[1] - e[j].at[1]) > 8 || !pieces_cross(d[i].at, d[i + 1].at, e[j].at, e[j + 1].at, .2f, &u, &v)) continue;
            Cross c; c.way = w.id; float there[3]; place(d, i, u, c.at, &c.s, &c.seg, &c.t); place(e, j, v, there, &c.s2, &c.seg2, &c.t2); if (std::fabs(there[2] - c.at[2]) < kLevel && !shared(c.at)) o.push_back(c); }
    }
    if (olds) for (const Guide& g : g_guides) {
        Span q; for (const auto& v : g.p) q.add(v[0], v[1]); if (!me.meets(q) || !old_there(g.index)) continue;
        const auto had = [&](const float* a) { for (const int n : {from, to}) if (const Node* m = node(n); m && m->old == g.index && flat(m->at, a) < 14) return true; return false; };
        for (size_t j = 0; j + 1 < g.p.size(); ++j) { const float r = flat(g.p[j].data(), g.p[j + 1].data()) + 4; for (size_t i = 0; i + 1 < d.size(); ++i) { float u, v; // drawing along an old road is no crossing: it has to go over at 25 degrees or more
            if (std::fabs(d[i].at[0] - g.p[j][0]) > r || std::fabs(d[i].at[1] - g.p[j][1]) > r || !pieces_cross(d[i].at, d[i + 1].at, g.p[j].data(), g.p[j + 1].data(), .42f, &u, &v)) continue;
            Cross c; c.old = g.index; place(d, i, u, c.at, &c.s, &c.seg, &c.t); const float z = g.p[j][2] + (g.p[j + 1][2] - g.p[j][2]) * v; if (std::fabs(z - c.at[2]) < kLevel && !had(c.at)) o.push_back(c); } }
    }
    std::sort(o.begin(), o.end(), [](const Cross& a, const Cross& b) { return a.s < b.s; }); return o;
}
void meet(int gone, int keep) // two points become one; the roads of the first now end on the second
{
    if (gone == keep) return; Node* const k = node(keep); const Node* const g = node(gone); if (!k || !g) return; if (k->old < 0) k->old = g->old; if (!k->ring) k->turn = std::max(k->turn, g->ring ? 0.f : g->turn);
    for (Way& w : g_roads.ways) { if (w.from == gone) { w.from = keep; if (k->ring) onto_ring(*k, w.p[1].at, w.p.front().at); else std::memcpy(w.p.front().at, k->at, 12); } if (w.to == gone) { w.to = keep; if (k->ring) onto_ring(*k, w.p[w.p.size() - 2].at, w.p.back().at); else std::memcpy(w.p.back().at, k->at, 12); } }
    std::erase_if(g_roads.nodes, [&](const Node& n) { return n.id == gone; }); std::erase_if(g_roads.ways, [](const Way& w) { return w.from == w.to && long_(w) < 30; });
}
bool cross_ring(int id, std::vector<int>& ids) // a road drawn right over a roundabout ends on its ring, and goes on from it on the other side
{
    for (const Node& r : std::vector<Node>(g_roads.nodes)) {
        const Way* const w = way(id); if (!r.ring || !w || w->from == r.id || w->to == r.id) continue; const std::vector<Dot> d = dots(w->p, 2); size_t a = d.size(), b = 0; for (size_t i = 0; i < d.size(); ++i) if (flat(d[i].at, r.at) < r.radius && std::fabs(d[i].at[2] - r.at[2]) < kLevel) { a = std::min(a, i); b = i; }
        if (a >= b || d[a].s < 5 || d.back().s - d[b].s < 5) continue;
        size_t n = g_roads.ways.size(); split(id, d[b].seg, d[b].t); if (g_roads.ways.size() == n) continue; const int rest = g_roads.ways.back().id; n = g_roads.ways.size(); split(id, d[a].seg, d[a].t); if (g_roads.ways.size() == n) { ids.push_back(rest); continue; } const int middle = g_roads.ways.back().id;
        std::erase_if(g_roads.ways, [&](const Way& q) { return q.id == middle; }); way(id)->to = r.id; way(rest)->from = r.id; settle(*way(id)); settle(*way(rest)); ids.push_back(rest); return true;
    }
    return false;
}
bool cross_self(int id, std::vector<int>& ids) // a road that runs over itself
{
    const Way* const w = way(id); if (!w) return false; const std::vector<Dot> d = dots(w->p, 3); const float len = d.empty() ? 0 : d.back().s;
    for (size_t i = 0; i + 1 < d.size(); ++i) for (size_t j = i + 2; j + 1 < d.size(); ++j) { float u, v;
        if (d[j].s - d[i].s < 30 || std::fabs(d[i].at[0] - d[j].at[0]) > 8 || std::fabs(d[i].at[1] - d[j].at[1]) > 8 || (w->from == w->to && d[i].s < 14 && len - d[j].s < 14) || d[i].seg == d[j + 1].seg || !pieces_cross(d[i].at, d[i + 1].at, d[j].at, d[j + 1].at, .2f, &u, &v)) continue;
        Cross a, b; place(d, i, u, a.at, &a.s, &a.seg, &a.t); place(d, j, v, b.at, &b.s, &b.seg, &b.t); if (std::fabs(a.at[2] - b.at[2]) >= kLevel || a.seg == b.seg || a.s < 3 || len - b.s < 3) continue;
        size_t n = g_roads.ways.size(); const int late = split(id, b.seg, b.t); if (g_roads.ways.size() > n) ids.push_back(g_roads.ways.back().id); n = g_roads.ways.size(); const int early = split(id, a.seg, a.t); if (g_roads.ways.size() > n) ids.push_back(g_roads.ways.back().id); meet(late, early); return true; }
    return false;
}
// ---- how close two points of roads may be: junctions as wide as their roads must not lie over each other ----
float node_half(int id) { float h = 0; for (const Way& w : g_roads.ways) if (w.from == id || w.to == id) h = std::max(h, w.look.width() / 2); return h; }
float apart(float a, float b) { return std::max(12.f, a + b + 4); } // a, b: half as wide as the two roads
int crowded(const float* at_, float half, int without = 0) // the nearest point that is too close to a new one here, at the same height; 0 = there is room
{
    int o = 0; float best = 9e9f; for (const Node& n : g_roads.nodes) { if (n.id == without || n.ring || std::fabs(n.at[2] - at_[2]) >= kLevel) continue; const float d = flat(n.at, at_); if (d < best && d < (g_only == 2 ? std::max(4.f, half + node_half(n.id) + 1.5f) : apart(half, node_half(n.id))) && of_it(n)) { best = d; o = n.id; } } return o;
}
const Way* short_link(int a, int b) { for (const Way& w : g_roads.ways) if (((w.from == a && w.to == b) || (w.from == b && w.to == a)) && long_(w) < 40) return &w; return nullptr; }
int merge_close(const std::vector<int>& ids) // two junctions of these roads with only a stump of road between them are one junction
{
    int made = 0; for (int round = 0; round < 20; ++round) {
        int gone = 0, keep = 0; for (const int id : ids) { const Way* const w = way(id); if (!w || w->from == w->to) continue; for (const Way& q : g_roads.ways) { if (q.from == q.to || (q.id != id && q.from != w->from && q.from != w->to && q.to != w->from && q.to != w->to)) continue; const Node *a = node(q.from), *b = node(q.to); if (!a || !b || a->ring || b->ring || (a->old >= 0 && b->old >= 0)) continue;
            const int ka = arms(a->id), kb = arms(b->id); if (ka < 2 || kb < 2 || std::max(ka, kb) < 3 || long_(q) >= apart(node_half(a->id), node_half(b->id))) continue; const bool stay = b->old >= 0 || (a->old < 0 && kb > ka); gone = stay ? a->id : b->id; keep = stay ? b->id : a->id; break; } if (gone) break; }
        if (!gone) break; meet(gone, keep); for (Way& w : g_roads.ways) if (w.from == keep || w.to == keep) settle(w); ++made; }
    return made;
}
// gives every road in ids its junctions with all others; ids then also holds the pieces they were cut into. How many were made?
int join_roads(std::vector<int>& ids, bool olds)
{
    int made = 0;
    for (int round = 0; round < 80; ++round) {
        bool again = false; std::erase_if(ids, [](int id) { return !way(id); });
        for (size_t i = 0; i < ids.size() && !again; ++i) {
            const int id = ids[i]; const Only only_(way(id)->look); if ((!way(id)->look.foot && cross_ring(id, ids)) || cross_self(id, ids)) { ++made; again = true; break; }
            const Way* w = way(id); if (!w) continue; const std::vector<Cross> c = crossings(w->p, id, w->from, w->to, olds && !w->look.foot); if (c.empty()) continue; const Cross x = c.front(); again = true; ++made;
            int keep = 0; float half = 9; if (x.way) { // on the other road: its end if that is close, else it is cut here
                const Way& q = *way(x.way); half = q.look.width() / 2; const Node *a = node(q.from), *b = node(q.to); const float rest = long_(q) - x.s2, near_ = std::max(8.f, apart(half, w->look.width() / 2)); const auto real = [&](const Node* e, float l) { return e && !e->ring && (l < 8 || (l < near_ && arms(e->id) > 1)); };
                if (real(a, x.s2)) keep = a->id; else if (real(b, rest)) keep = b->id; else { const size_t n = g_roads.ways.size(); keep = split(x.way, x.seg2, x.t2); if (g_roads.ways.size() > n && std::find(ids.begin(), ids.end(), x.way) != ids.end()) ids.push_back(g_roads.ways.back().id); } }
            else for (const Guide& g : g_guides) if (g.index == x.old) half = g.width / 2;
            w = way(id); const float len = long_(*w); const int first = w->from, last = w->to; const size_t n = g_roads.ways.size(); const int mine = split(id, x.seg, x.t); const int tail = g_roads.ways.size() > n ? g_roads.ways.back().id : 0; if (tail) ids.push_back(tail);
            if (keep) meet(mine, keep); else if (Node* q = node(mine)) q->old = x.old;
            // a stump that only just reaches over the other road goes away
            const auto stump = [&](int piece, float l, int end) { const Node* e = node(end); if (tail && l < half + 6 && e && !e->ring && e->old < 0 && arms(end) == 1) std::erase_if(g_roads.ways, [&](const Way& q) { return q.id == piece; }); }; stump(tail, len - x.s, last); stump(id, x.s, first);
        }
        if (!again) break;
    }
    std::erase_if(ids, [](int id) { return !way(id); }); merge_close(ids); std::erase_if(ids, [](int id) { return !way(id); }); tidy(); return made;
}
int laid_over(std::vector<int>& ids) // an old road that lies wholly under the one just drawn makes room for it: two on top of each other were cut to pieces until nothing was left. Where other roads leave the old one, they meet the new one. How many went?
{
    const auto on_it = [](const std::vector<Dot>& line_, const float* a, float room, Dot* at_ = nullptr) { float best = 9e9f; for (const Dot& d : line_) if (const float l = flat(d.at, a); l < best && std::fabs(d.at[2] - a[2]) < kLevel) { best = l; if (at_) *at_ = d; } return best < room; }; const auto room_ = [](const Way& a, const Way& b) { return std::max(2.f, .8f * std::min(a.look.width(), b.look.width()) / 2); };
    if (ids.size() != 1 || !way(ids[0])) return 0; std::vector<int> old_; { const Way& w = *way(ids[0]); const std::vector<Dot> its = dots(w.p, 1.5f); float x0 = 9e9f, y0 = 9e9f, x1 = -9e9f, y1 = -9e9f; for (const Dot& d : dots(w.p, 6)) x0 = std::min(x0, d.at[0]), y0 = std::min(y0, d.at[1]), x1 = std::max(x1, d.at[0]), y1 = std::max(y1, d.at[1]);
        for (const Way& q : g_roads.ways) { if (q.id == w.id || q.look.foot != w.look.foot || q.from == q.to) continue; const float r = room_(w, q) + 4; if (std::any_of(q.p.begin(), q.p.end(), [&](const Bend& b) { return b.at[0] < x0 - r || b.at[1] < y0 - r || b.at[0] > x1 + r || b.at[1] > y1 + r; })) continue; const std::vector<Dot> d = dots(q.p, 3); if (d.back().s > 4 && std::all_of(d.begin(), d.end(), [&](const Dot& e) { return on_it(its, e.at, room_(w, q)); })) old_.push_back(q.id); } }
    if (old_.empty()) return 0; const auto gone = [&](int id) { return std::find(old_.begin(), old_.end(), id) != old_.end(); };
    for (int round = 0; round < 60; ++round) { bool again = false; for (const Node& n : g_roads.nodes) { if (n.ring || again) continue; bool under = false, other_ = n.turn > 0 || n.old >= 0; for (const Way& q : g_roads.ways) if (q.from == n.id || q.to == n.id) (gone(q.id) ? under : other_) = true; if (!under || !other_ || std::any_of(ids.begin(), ids.end(), [&](int id) { return way(id)->from == n.id || way(id)->to == n.id; })) continue; // other roads meet the old one here
            for (const int id : ids) { const Way& w = *way(id); Dot d; if (!on_it(dots(w.p, 1.5f), n.at, 9e9f, &d) || d.s < 4 || long_(w) - d.s < 4) continue; const int keep = n.id; const size_t k = g_roads.ways.size(); const int mine = split(id, d.seg, d.t); if (!mine) break; if (g_roads.ways.size() > k) ids.push_back(g_roads.ways.back().id); meet(mine, keep); for (const int i : ids) if (Way* const z = way(i); z && (z->from == keep || z->to == keep)) settle(*z); again = true; break; } if (again) break; } if (!again) break; }
    for (const int id : old_) if (const Way* const q = way(id)) for (const int r : q->replaces) if (Way* const w = way(ids[0]); w && std::find(w->replaces.begin(), w->replaces.end(), r) == w->replaces.end()) w->replaces.push_back(r); std::erase_if(g_roads.ways, [&](const Way& q) { return gone(q.id); }); tidy(); return static_cast<int>(old_.size());
}
Near near_old(float x, float y, float reach) // the island's own roads
{
    Near b; const float q[2] = {x, y}; for (const Guide& g : g_guides) for (size_t j = 0; j + 1 < g.p.size(); ++j) {
        const float *a = g.p[j].data(), *c = g.p[j + 1].data(); if (std::fabs(a[0] - x) > reach + 60 || std::fabs(a[1] - y) > reach + 60) continue; const float dx = c[0] - a[0], dy = c[1] - a[1], t = std::clamp(((x - a[0]) * dx + (y - a[1]) * dy) / std::max(1e-3f, dx * dx + dy * dy), 0.f, 1.f); const float at_[3] = {a[0] + dx * t, a[1] + dy * t, a[2] + (c[2] - a[2]) * t}; const float l = flat(at_, q);
        if (l < reach && l < b.d && old_there(g.index)) { b = {}; b.old = g.index; b.d = l; std::memcpy(b.at, at_, 12); } }
    return b;
}
float junction_half(int id, int without) // half as wide as the widest road that meets here; 0 = no junction
{
    const Node* const n = node(id); if (!n || n->ring || all_arms(*n) < 3) return 0; float h = 0; for (const Way& w : g_roads.ways) if (w.id != without && (w.from == id || w.to == id)) h = std::max(h, w.look.width() / 2); if (n->old >= 0) for (const Guide& g : g_guides) if (g.index == n->old) h = std::max(h, g.width / 2); return h;
}
