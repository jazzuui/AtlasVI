// paint.inl: painting the ground: sand, moss, grass, jungle. The game's fine ground mixes four pictures by four numbers at every point; painting changes these numbers, the pictures are the map's own.
// One number a metre: three weights and how much of it is painted (0 = the ground as it was). The far ground has one plain picture and stays as it is until the island is built.
enum Soil { Sand_, Moss_, Grass_, Jungle_, Before_ }; constexpr int Soils = 5;
constexpr const char* kSoil[Soils] = {"Golden sand", "Mossy sand", "Fresh grass", "Jungle leaves", "As it was"}; constexpr const char* kSoilKey[4] = {"golden sand", "mossy sand", "fresh grass", "jungle leaves"};
constexpr const char* kSoilHelp[Soils] = {"Beaches and bare paths", "Sand with green in it, good for edges", "Meadows. Covers old sand roads too", "Dark leaves on the ground, for under the trees", "Takes your paint away again"};
constexpr float kSoilWeight[4][3] = {{255, 0, 0}, {0, 255, 0}, {0, 0, 255}, {0, 0, 0}};
struct { bool on = false; int soil = Grass_; } Paint;
std::optional<PaintStroke> g_stroke_paint;
PaintField& touch_paint(int fi, int fj)
{
    const int64_t k = key(fi, fj); const auto [f, fresh] = g_paint.try_emplace(k); if (fresh) f->second.fill(0); if (!g_stroke_paint) g_stroke_paint.emplace(); if (!g_stroke_paint->count(k)) g_stroke_paint->emplace(k, f->second); return f->second;
}
uint32_t painted(uint32_t was, int soil, float k) // one point after the brush went over it with force k
{
    const float a = static_cast<float>(was >> 24) / 255; if (soil == Before_) { const float b = a * (1 - k); return (was & 0xFFFFFF) | static_cast<uint32_t>(std::lround(std::max(0.f, b * 255 - (k > .02f ? .5f : 0)))) << 24; }
    const float b = a + (1 - a) * k; if (b <= 0) return was; uint32_t o = std::min(255u, static_cast<uint32_t>(std::ceil(b * 255 - .01f))) << 24;
    for (int c = 0; c < 3; ++c) { const float had = static_cast<float>((was >> 8 * c) & 255), v = (had * a * (1 - k) + kSoilWeight[soil][c] * (1 - (a * (1 - k)) / b) * b) / b; const float to = kSoilWeight[soil][c], q = to > had ? std::ceil(v - .01f) : std::floor(v + .01f); o |= static_cast<uint32_t>(std::clamp(q, 0.f, 255.f)) << 8 * c; }
    return o;
}
void dab_paint(float x, float y, float dt)
{
    const float r = g_set.size, soft = std::max(.02f, g_set.soft); const int x0 = static_cast<int>(std::floor(x - r)), y0 = static_cast<int>(std::floor(y - r)), x1 = static_cast<int>(std::ceil(x + r)), y1 = static_cast<int>(std::ceil(y + r));
    for (int fj = down(y0); fj <= down(y1); ++fj) for (int fi = down(x0); fi <= down(x1); ++fi) {
        PaintField* field = nullptr; const auto had = g_paint.find(key(fi, fj)); if (Paint.soil == Before_ && had == g_paint.end()) continue;
        for (int q = std::max(y0, fj * 64); q <= std::min(y1, fj * 64 + 63); ++q) for (int p = std::max(x0, fi * 64); p <= std::min(x1, fi * 64 + 63); ++p) {
            const float d = std::hypot(static_cast<float>(p) - x, static_cast<float>(q) - y) / r; if (d >= 1) continue; float k = ease((1 - d) / soft) * allow_at(p, q);
            if (g_set.steep && k > 0) { const float gx = (height(static_cast<float>(p) + 2, static_cast<float>(q)) - height(static_cast<float>(p) - 2, static_cast<float>(q))) / 4, gy = (height(static_cast<float>(p), static_cast<float>(q) + 2) - height(static_cast<float>(p), static_cast<float>(q) - 2)) / 4, s = ease((std::hypot(gx, gy) - .30f) / .20f); k *= g_set.steep == 1 ? s : 1 - s; }
            k = std::min(1.f, k * g_set.strength * dt * .5f); if (k <= .002f) continue; if (!field) field = &touch_paint(fi, fj); uint32_t& v = (*field)[static_cast<size_t>((q & 63) * 64 + (p & 63))]; v = painted(v, Paint.soil, k);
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
