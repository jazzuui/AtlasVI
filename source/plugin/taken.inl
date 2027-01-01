// taken.inl: the game takes the new files of a Save while it runs (build.inl, step 2). The pieces whose files are new ones leave the stage and come back out of them, and then they hold all of the work already.
// The editor used to learn that only when all was over. Until then every piece that came back got its changes a second time: for a second a new mountain stood twice as high, and hundreds of pieces went to the
// card for nothing, so many at once that the game stopped (2026-12-31, a mountain of 1,800 m). So the editor looks for itself behind which piece another file lies. From that tick on the new plan is what is built,
// and nothing that comes in has to be bent.
extern std::vector<uint32_t> g_mine; void find_mine(bool anew); // sculptor.cpp: the pieces that carry changes of ours
constexpr uint64_t kWhereTable = 0x0ABCC598; // the game's table: which file lies behind which place
struct { std::vector<std::array<uint32_t, 3>> was; bool over = false; Fields land; PaintStroke paint; StoneStroke stone; } Tk; // was: a piece, its place in that table, the file that lay there before. over: the new plan counts already, and this is what counted before
bool other_file(const std::array<uint32_t, 3>& w) { uint32_t f = 0; return careful(&f, at<const uint32_t*>(kWhereTable) + w[1], 4) && f != w[2]; }
void taking_begins() // the game is asked to take the new files
{
    Tk = {}; find_mine(true);
    for (const uint32_t t : g_mine) {
        void* store = nullptr; if (!careful(&store, &at<void*>(kModules) + g_tiles[t].kind, sizeof store) || !store) continue; struct Live& l = g_live[t]; if (l.slot == UINT32_MAX) l.slot = slot_of(g_tiles[t]); if (l.slot == UINT32_MAX) continue;
        const uint32_t place = get<uint32_t>(store, 8) + l.slot; uint32_t f = 0; if (careful(&f, at<const uint32_t*>(kWhereTable) + place, 4)) Tk.was.push_back({t, place, f});
    }
}
void as_from_file(const Next& n) // a piece the game has not let go of shows its old file, bent: it is brought to the new plan, and from now on it counts as if it had come out of the new file
{
    Cost c; if (!reshape_model(n.d, *n.t, *n.l, c, true) || n.l->parts.empty()) return; std::memcpy(n.l->head.data(), n.l->parts[0].points, 128); n.l->model = n.d; n.l->parts.clear(); n.l->rest.reset(); n.l->as_built = true;
}
void taking_tick() // in every tick, before came_back() looks for what has come in
{
    if (B.step != 2 || Tk.over || std::none_of(Tk.was.begin(), Tk.was.end(), other_file)) return;
    const double began = now(); Tk.over = true; const Rock rock = g_rock_built; Tk.land = std::move(g_built); Tk.paint = std::move(g_built_paint); Tk.stone = std::move(g_built_stone); read_built(true, false); forget_pieces();
    // Bent from what was built before to what is built now: for this moment the two take the places of the user's plan and of what is built. Work done since the Save comes on top of it later, as on every other piece
    const Rock mine = g_rock, fresh = g_rock_built; Fields fit; const auto turn = [&] { g_change.swap(g_built); g_built.swap(Tk.land); g_paint.swap(g_built_paint); g_built_paint.swap(Tk.paint); g_stone.swap(g_built_stone); g_built_stone.swap(Tk.stone); g_fit.swap(fit); g_same_field.clear(); };
    const auto back = [&] { g_fit.swap(fit); g_built_stone.swap(Tk.stone); g_stone.swap(g_built_stone); g_built_paint.swap(Tk.paint); g_paint.swap(g_built_paint); g_built.swap(Tk.land); g_change.swap(g_built); g_same_field.clear(); };
    turn(); g_rock = fresh; g_rock_built = rock; uint32_t other = 0; std::vector<Next> held; for (const auto& w : Tk.was) if (other_file(w)) { ++other; if (const Next n = in_memory(w[0]); n.d) { held.push_back(n); as_from_file(n); if (held.size() <= 6) log("[Sculptor] build: still in memory: a piece %.0f m wide at %.0f %.0f", 2 * n.t->half, n.t->x, n.t->y); } }
    g_rock = mine; g_rock_built = fresh; back(); Cost c; for (const Next& n : held) (void)reshape_model(n.d, *n.t, *n.l, c, true); // what was done since the Save
    log("[Sculptor] build: the game has the new files of %u pieces of ground, %zu of them still in memory; this took %.0f ms", other, held.size(), now() - began);
}
