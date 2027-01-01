// paint.inl: painting the ground: sand, moss, grass, jungle, and rock (how rock is kept: stones.inl). The game's fine ground mixes four pictures by four numbers at every point; painting changes these numbers, the pictures are the map's own.
// One number a metre: three weights and how much of it is painted (0 = the ground as it was). The far ground has one plain picture and stays as it is until the island is built.
struct Folder { const char* name; int n, l[8]; }; // materials by kind, on the Paint and the Roads page
enum Soil { Sand_, Moss_, Grass_, Jungle_, Before_, Stone_ /* and the other rocks behind it */ }; constexpr int Soils = 5, Materials = Soils + rock::kKinds;
constexpr const char* kSoil[] = {"Golden sand", "Mossy sand", "Fresh grass", "Jungle leaves", "As it was", "Grey rock", "Brown rock", "Sandstone", "Slate", "Pale rock", "Craggy rock"}; static_assert(std::size(kSoil) == Materials); constexpr const char* kSoilKey[4] = {"golden sand", "mossy sand", "fresh grass", "jungle leaves"};
constexpr const char* kSoilHelp[Materials] = {"Beaches and bare paths", "Sand with green in it, good for edges", "Meadows. Covers old sand roads too", "Dark leaves on the ground, for under the trees", "Takes your paint away again", "Mountains and cliffs", "Earthy cliffs, good between green slopes", "Warm rock for coasts and canyons", "Nearly black, for sharp peaks", "Bright rock with big smooth faces", "Rough rock, full of cracks"};
constexpr Folder kSoilFolder[] = {{"Sand", 2, {Sand_, Moss_}}, {"Grass", 2, {Grass_, Jungle_}}, {"Rock", rock::kKinds, {Stone_, Stone_ + 1, Stone_ + 2, Stone_ + 3, Stone_ + 4, Stone_ + 5}}}; constexpr int SoilFolders = 3; static_assert(rock::kKinds == 6); constexpr float kSoilWeight[4][3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {0, 0, 0}};
struct { bool on = false; int soil = Grass_; float vary = .6f; } Paint; // vary: how much of the other grounds is mixed in, in patches. One picture alone repeats every few metres, and a big meadow of it looks knitted
void mix_of(int soil, float x, float y, float vary, float* s) // the four shares at this place: patches of some 40 m, broken up by smaller ones
{
    const struct Same { uint32_t was = g_seed; Same() { g_seed = 7; } ~Same() { g_seed = was; } } same; /* the patches of a map stay where they are, whatever new island or rough ground came between */ const float a = bumps(x * .55f + 140, y * .55f - 90), b = bumps(x * 2.2f - 35, y * 2.2f + 610), n = a * .75f + b * .55f, m = bumps(y * .8f + 77, x * .8f + 303) * .8f - b * .35f; const auto part = [&](float v, float most) { return vary * std::clamp(v, 0.f, most); }; for (int i = 0; i < 4; ++i) s[i] = 0;
    if (soil == Jungle_) { s[Grass_] = part(.34f + .9f * n, .85f); s[Moss_] = part(.45f * m - .02f, .2f); } else if (soil == Grass_) { s[Jungle_] = part(.26f + .8f * n, .75f); s[Moss_] = part(.45f * m, .24f); } else if (soil == Moss_) { s[Grass_] = part(.28f + .8f * n, .7f); s[Sand_] = part(.1f + .7f * m, .45f); } else s[Moss_] = part(.5f * n - .08f, .22f);
    float rest = 0; for (int i = 0; i < 4; ++i) rest += s[i]; if (rest > .92f) { for (int i = 0; i < 4; ++i) s[i] *= .92f / rest; rest = .92f; } s[soil] = 1 - rest;
}
const float (*wanted_mix(int soil, int fi, int fj))[3] // the same for a whole field, kept: a big brush goes over the same places many times a second
{
    using Mix = std::array<float[3], 64 * 64>; static std::unordered_map<int64_t, std::unique_ptr<Mix>> kept; static int of = -1; static float vary = -1; if (of != soil || vary != Paint.vary || kept.size() > 1500) { kept.clear(); of = soil; vary = Paint.vary; }
    std::unique_ptr<Mix>& f = kept[key(fi, fj)]; if (!f) { f = std::make_unique<Mix>(); for (int j = 0; j < 64; ++j) for (int i = 0; i < 64; ++i) { float s[4]; mix_of(soil, static_cast<float>(fi * 64 + i), static_cast<float>(fj * 64 + j), vary, s); for (int c = 0; c < 3; ++c) (*f)[static_cast<size_t>(j * 64 + i)][c] = std::round(s[c] * 255); } } return f->data();
}
std::optional<PaintStroke> g_stroke_paint;
PaintField& touch_paint(int fi, int fj)
{
    const int64_t k = key(fi, fj); const auto [f, fresh] = g_paint.try_emplace(k); if (fresh) f->second.fill(0); if (!g_stroke_paint) g_stroke_paint.emplace(); if (!g_stroke_paint->count(k)) g_stroke_paint->emplace(k, f->second); return f->second;
}
uint32_t painted(uint32_t was, int soil, float k, const float* mix = nullptr) // one point after the brush went over it with force k
{
    const float a = static_cast<float>(was >> 24) / 255; if (soil == Before_) { const float b = a * (1 - k); return (was & 0xFFFFFF) | static_cast<uint32_t>(std::lround(std::max(0.f, b * 255 - (k > .02f ? .5f : 0)))) << 24; }
    const float b = a + (1 - a) * k; if (b <= 0) return was; uint32_t o = std::min(255u, static_cast<uint32_t>(std::ceil(b * 255 - .01f))) << 24;
    for (int c = 0; c < 3; ++c) { const float had = static_cast<float>((was >> 8 * c) & 255), to = mix ? mix[c] : kSoilWeight[soil][c], v = (had * a * (1 - k) + to * (1 - (a * (1 - k)) / b) * b) / b, q = to > had ? std::ceil(v - .01f) : std::floor(v + .01f); o |= static_cast<uint32_t>(std::clamp(q, 0.f, 255.f)) << 8 * c; }
    return o;
}
StoneField& touch_stone(int fi, int fj); std::array<uint8_t, 64 * 64>& over_stone(int fi, int fj); uint16_t stoned(uint16_t was, int kind, float k, uint8_t& over); uint16_t unstoned(uint16_t was, float k); uint16_t grounded(uint16_t was, int itself, float k); // stones.inl
void dab_paint(float x, float y, float dt)
{
    const int stone_ = Paint.soil - Stone_ + 1; Whole up; // which rock the brush paints; none: 0 and less
    const float r = g_set.size, soft = std::max(.02f, g_set.soft); const int x0 = static_cast<int>(std::floor(x - r)), y0 = static_cast<int>(std::floor(y - r)), x1 = static_cast<int>(std::ceil(x + r)), y1 = static_cast<int>(std::ceil(y + r));
    for (int fj = down(y0); fj <= down(y1); ++fj) for (int fi = down(x0); fi <= down(x1); ++fi) {
        PaintField* field = nullptr; StoneField* stone = nullptr; std::array<uint8_t, 64 * 64>* over = nullptr; const bool had = g_paint.count(key(fi, fj)) > 0, had_stone = g_stone.count(key(fi, fj)) > 0; if (Paint.soil == Before_ && !had && !had_stone) continue; const float (*mix)[3] = nullptr; const bool mixes = Paint.soil != Before_ && Paint.vary > .01f;
        for (int q = std::max(y0, fj * 64); q <= std::min(y1, fj * 64 + 63); ++q) for (int p = std::max(x0, fi * 64); p <= std::min(x1, fi * 64 + 63); ++p) {
            const float d = std::hypot(static_cast<float>(p) - x, static_cast<float>(q) - y) / r; if (d >= 1) continue; float k = ease((1 - d) / soft) * allow_at(p, q);
            if (g_set.steep && k > 0) { const float gx = (height(static_cast<float>(p) + 2, static_cast<float>(q)) - height(static_cast<float>(p) - 2, static_cast<float>(q))) / 4, gy = (height(static_cast<float>(p), static_cast<float>(q) + 2) - height(static_cast<float>(p), static_cast<float>(q) - 2)) / 4, s = ease((std::hypot(gx, gy) - .30f) / .20f); k *= g_set.steep == 1 ? s : 1 - s; }
            k = std::min(1.f, k * g_set.strength * dt * .5f); if (k <= .002f) continue;
            const size_t n_ = static_cast<size_t>((q & 63) * 64 + (p & 63)); if (stone_ > 0) { if (!stone) { stone = &touch_stone(fi, fj); over = &over_stone(fi, fj); } uint16_t& s = (*stone)[n_]; s = stoned(s, stone_, k, (*over)[n_]); continue; }
            if (Paint.soil == Before_) { if (had_stone) { if (!stone) stone = &touch_stone(fi, fj); uint16_t& s = (*stone)[n_]; s = unstoned(s, k); } if (!had) continue; }
            else if (g_rock.on || had_stone) { const int itself = rock_itself(up, p, q, 1, nullptr); const uint16_t is = had_stone || stone ? (stone ? *stone : g_stone[key(fi, fj)])[n_] : uint16_t{0}; if (itself || is & 15) { if (!stone) stone = &touch_stone(fi, fj); (*stone)[n_] = grounded(is, itself, k); } } // ground over rock: the ground is seen
            if (!field) field = &touch_paint(fi, fj); const size_t at_ = static_cast<size_t>((q & 63) * 64 + (p & 63)); if (mixes && !mix) mix = wanted_mix(Paint.soil, fi, fj); uint32_t& v = (*field)[at_]; v = painted(v, Paint.soil, k, mix ? mix[at_] : nullptr);
        }
    }
    g_worked[0] = x; g_worked[1] = y; g_worked[2] = 1; tiles_round(x, y, r + 2, wait_for);
}
void paint_fields(const PaintStroke& s) { for (const auto& [k, f] : s) tiles_round(static_cast<float>(static_cast<int>(k >> 32) * 64 + 32), static_cast<float>(static_cast<int>(static_cast<uint32_t>(k)) * 64 + 32), 34, wait_for); }
std::string paint_text(std::string* bin) // the plan's part; the numbers themselves go into paint.bin, 64 x 64 a field, 4 bytes each
{
    std::vector<int64_t> keys; for (const auto& [k, f] : g_paint) if (std::any_of(f.begin(), f.end(), [](uint32_t v) { return v >> 24; })) keys.push_back(k); std::sort(keys.begin(), keys.end()); std::string l; for (const int64_t k : keys) { bin->append(reinterpret_cast<const char*>(g_paint[k].data()), sizeof(PaintField)); char t[60]; std::snprintf(t, sizeof t, "%s[%d, %d]", l.empty() ? "" : ", ", static_cast<int>(k >> 32), static_cast<int>(static_cast<uint32_t>(k))); l += t; }
    std::string o = "{\"file\": \"paint.bin\", \"kinds\": ["; for (int i = 0; i < 4; ++i) o += (i ? ", \"" : "\"") + std::string(kSoilKey[i]) + "\""; return o + "], \"fields\": [" + l + "]}";
}
