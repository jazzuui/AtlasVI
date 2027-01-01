// isles.inl: a whole new island out of the sea with one click: an uneven coast, a beach, hills in the middle, and a soft slope down to the sea floor
struct { float size = 250, high = 25; bool green = true; } g_isle_look; bool g_on_water = false; // on water: the mouse meets the sea's surface, not its floor
float isle_edge(float a, float r) { return r * std::clamp(1 + .30f * bumps(std::cos(a) * 30 + 911, std::sin(a) * 30 - 377), .55f, 1.4f); }
float isle_round(float a, float r) // the coast without its small notches: the middle of 60 degrees of it
{
    static std::array<float, 361> l{}; static float of = 0; static uint32_t seed = 0; if (of != r || seed != g_seed) { std::array<float, 360> e{}; for (int i = 0; i < 360; ++i) e[static_cast<size_t>(i)] = isle_edge(static_cast<float>(i) * 3.14159265f / 180, r); for (int i = 0; i < 360; ++i) { float s = 0, w = 0; for (int k = -45; k <= 45; ++k) { const float q = 1 + std::cos(static_cast<float>(k) * 3.14159265f / 45); s += q * e[static_cast<size_t>((i + k + 360) % 360)]; w += q; } l[static_cast<size_t>(i)] = s / w; } l[360] = l[0]; of = r; seed = g_seed; }
    const float d = std::clamp((a < 0 ? a + 2 * 3.14159265f : a) * 180 / 3.14159265f, 0.f, 359.99f); const size_t i = static_cast<size_t>(d); return l[i] + (l[i + 1] - l[i]) * (d - static_cast<float>(i));
}
float isle_in(float dx, float dy, float r) // how far inside of the coast. The coast is uneven by direction, and all directions meet in the middle: its notches end behind the beach and its big bays before the middle, else folds run to it like a star
{
    const float a = std::atan2(dy, dx), edge = isle_edge(a, r), d = std::hypot(dx, dy); if (d >= edge) return edge - d; const float big = isle_round(a, r), notch = (edge - big) * (1 - ease((edge - d) / (r * .3f))), whole = r + (big - r) * ease(d / (big * .8f)); return std::max(0.f, whole + notch - d);
}
bool isle_fits(float x, float y) // all of it must lie in open water: the middle, and rings out to a little beyond its coast
{
    const auto wet = [](float a, float b) { return height(a, b) < -1 && allow_at(static_cast<int>(std::floor(a)), static_cast<int>(std::floor(b))) > .99f; }; if (!wet(x, y)) return false;
    for (const float part : {.3f, .6f, .85f, 1.f, 1.12f}) for (int i = 0; i < 48; ++i) { const float a = static_cast<float>(i) * 3.14159265f / 24, q = isle_edge(a, g_isle_look.size) * part; if (!wet(x + std::cos(a) * q, y + std::sin(a) * q)) return false; } return true;
}
void dress_isle(float x, float y) // golden sand along the coast, grass above it, leaves on the hills: the same paint as the Paint page's, so it can be painted over and undone
{
    const float r = g_isle_look.size, all = r * 1.4f + 30; const int x0 = static_cast<int>(std::floor(x - all)), y0 = static_cast<int>(std::floor(y - all)), x1 = static_cast<int>(std::ceil(x + all)), y1 = static_cast<int>(std::ceil(y + all));
    for (int fj = down(y0); fj <= down(y1); ++fj) for (int fi = down(x0); fi <= down(x1); ++fi) {
        PaintField* field = nullptr;
        for (int q = std::max(y0, fj * 64); q <= std::min(y1, fj * 64 + 63); ++q) for (int p = std::max(x0, fi * 64); p <= std::min(x1, fi * 64 + 63); ++p) {
            const float dx = static_cast<float>(p) - x, dy = static_cast<float>(q) - y, in_ = isle_in(dx, dy, r); const float a = ease((in_ + 30) / 25) * allow_at(p, q); if (a <= .01f) continue; if (!field) field = &touch_paint(fi, fj);
            const float z = height(static_cast<float>(p), static_cast<float>(q)), n = bumps(static_cast<float>(p) * .7f + 500, static_cast<float>(q) * .7f), grass = ease((z - 1.9f + .5f * n) / 1.1f), leaves = .85f * ease((z - 9 + 5 * n) / 7);
            const auto part = [](float v) { return static_cast<uint32_t>(std::lround(std::clamp(v, 0.f, 1.f) * 255)); }; float sand_[4], grass_[4], leaf_[4], s[4]; mix_of(Sand_, static_cast<float>(p), static_cast<float>(q), Paint.vary, sand_); mix_of(Grass_, static_cast<float>(p), static_cast<float>(q), Paint.vary, grass_); mix_of(Jungle_, static_cast<float>(p), static_cast<float>(q), Paint.vary, leaf_); for (int i = 0; i < 4; ++i) s[i] = (1 - grass) * sand_[i] + grass * ((1 - leaves) * grass_[i] + leaves * leaf_[i]); (*field)[static_cast<size_t>((q & 63) * 64 + (p & 63))] = part(a) << 24 | part(s[Grass_]) << 16 | part(s[Moss_]) << 8 | part(s[Sand_]);
        }
    }
    tiles_round(x, y, all + 2, wait_for);
}
constexpr float kShelf = .25f; // how steeply it goes down under water
void grow_isle(float x, float y)
{
    const float r = g_isle_look.size, high = g_isle_look.high; float floor_ = 0; for (int i = 0; i < 16; ++i) floor_ = std::min(floor_, height(x + std::cos(static_cast<float>(i) * .39f) * r, y + std::sin(static_cast<float>(i) * .39f) * r)); const float skirt = std::clamp(-floor_ / kShelf, 20.f, 280.f), all = r * 1.4f + skirt; const int was = g_set.steep; g_set.steep = 0; g_levels = 1;
    over(x - all, y - all, x + all, y + all, [&](int i, int j, float z, const float*, int) -> float {
        const float dx = static_cast<float>(i) - x, dy = static_cast<float>(j) - y, d = std::hypot(dx, dy); if (d > all) return 0; const float in_ = isle_in(dx, dy, r); float w;
        if (in_ < 0) w = in_ * kShelf; else { const float beach = std::min(in_ * .05f, 2.2f), k = ease((in_ - 40) / (r * .7f)); w = beach + high * k * std::max(.15f, 1 + .55f * bumps(static_cast<float>(i) * .16f, static_cast<float>(j) * .16f)) + (in_ > 45 ? .35f * bumps(static_cast<float>(i), static_cast<float>(j)) * ease((in_ - 45) / 40) : 0); }
        return std::max(0.f, w - z);
    });
    g_set.steep = was; g_levels = 0; if (g_isle_look.green) dress_isle(x, y);
}
std::unordered_map<int64_t, bool> g_has_tile; bool has_tile(int64_t k) { const auto [i, fresh] = g_has_tile.try_emplace(k, false); if (fresh) if (const auto f = g_near.find(k); f != g_near.end()) for (const uint32_t t : f->second) if (g_tiles[t].kind != kTwin || (g_far_only && g_tiles[t].half < 80)) i->second = true; return i->second; }
void draw_net(float s) // new land where the game has no ground piece yet: seen as a net until the island is built
{
    int left = 2600; const float t = std::max(1.f, 1.3f * s);
    for (const auto& [k, f] : g_change) {
        const int fx = static_cast<int>(k >> 32) * 64, fy = static_cast<int>(static_cast<uint32_t>(k)) * 64; const float away = std::hypot(static_cast<float>(fx + 32) - E.x, static_cast<float>(fy + 32) - E.y); if (away > 2500 || left <= 0 || has_tile(k)) continue;
        const int step_ = away < 500 ? 16 : away < 1100 ? 32 : 64; for (int j = 0; j < 64; j += step_) for (int i = 0; i < 64; i += step_) { const float x = static_cast<float>(fx + i), y = static_cast<float>(fy + j), q = static_cast<float>(step_), z = height(x, y); if (z < -3 || std::hypot(x - E.x, y - E.y) < 1) continue;
            float ax, ay, bx, by; if (!on_screen(x, y, z, &ax, &ay)) continue; const float zr = height(x + q, y), zu = height(x, y + q), slope = std::hypot(zr - z, zu - z) / q; const Colour c = z < 0 ? Colour{.35f, .75f, .85f, .5f} : slope > .7f ? Colour{.70f, .68f, .64f, .9f} : z < 2.4f ? Colour{.98f, .88f, .62f, .95f} : Colour{.50f, .82f, .38f, .9f};
            if (on_screen(x + q, y, zr, &bx, &by)) { line(ax, ay, bx, by, c, t); --left; } if (on_screen(x, y + q, zu, &bx, &by)) { line(ax, ay, bx, by, c, t); --left; } }
    }
}
