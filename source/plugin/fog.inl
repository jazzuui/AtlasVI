// fog.inl: the fog on the big map, on or off. The game cuts its fog open with little shapes, one for every square that was walked on. Off: one of these shapes is lent and laid over the whole map; on: it gets its own corners back.
// Nothing is written into a save by that, and the game runs on a borrowed copy of the save anyway.
constexpr uint64_t kFogFollows = 0x0815AC2C9CD55EF4, kFogReset = 0x9388A28D14C34CC7, kFogList = 0x07BC7EA8; constexpr uint32_t kFogArea = 0x36548962;
struct { uint8_t* shape = nullptr; uint32_t id = 0, corners = 0, points = 0; uint16_t* corner = nullptr; float* point = nullptr; uint16_t old_corners[96]{}; float old_points[128]{}; } Lent;
template <class T> T part(const void* p, size_t at_) { T v; std::memcpy(&v, static_cast<const uint8_t*>(p) + at_, sizeof v); return v; }
bool fog_there() { return Lent.shape && part<uint32_t>(Lent.shape, 0) == Lent.id && part<uint16_t*>(Lent.shape, 40) == Lent.corner && part<float*>(Lent.shape, 56) == Lent.point; }
int fog_away(uint8_t* fog) noexcept // 1 the whole map is clear now, 0 there is no open square to lend yet, -1 the game is another one than we know
{
    __try {
        if (fog_there()) return 1; Lent.shape = nullptr; if (!fog) return 0; auto* const* const table = part<uint8_t* const*>(fog, 0x120); const uint32_t places = part<uint32_t>(fog, 0x128); if (!table || !places || places > 100) return -1;
        const uint8_t* e = table[kFogArea % places]; for (int i = 0; e && part<uint32_t>(e, 0) != kFogArea; ++i) { if (i > 100) return -1; e = part<const uint8_t*>(e, 0x10); } const uint8_t* const area = e ? part<const uint8_t*>(e, 8) : nullptr; if (!area) return 0; const uint32_t groups = part<uint32_t>(area, 0x88); uint8_t* const group = part<uint8_t*>(area, 0x90); if (groups > 100000) return -1;
        for (uint32_t g = 0; group && g < groups; ++g) for (uint32_t j = 0; j < 15; ++j) {
            uint8_t *const one = group + 0x410ull * g, *const shape = one + 0x10 + 64ull * j; if (one[j] & 0x80) continue; const uint32_t c = part<uint32_t>(shape, 32), n = part<uint32_t>(shape, 48); auto* const corner = part<uint16_t*>(shape, 40); auto* const point = part<float*>(shape, 56); if (c < 6 || c > 96 || c % 3 || n < 4 || n > 64 || !corner || !point) continue;
            Lent.id = part<uint32_t>(shape, 0); Lent.corners = c; Lent.points = n; Lent.corner = corner; Lent.point = point; std::memcpy(Lent.old_corners, corner, c * 2ull); std::memcpy(Lent.old_points, point, n * 8ull); Lent.shape = shape;
            constexpr float far_ = 45000; constexpr float all[4][2] = {{-far_, -far_}, {far_, -far_}, {-far_, far_}, {far_, far_}}; constexpr uint16_t two[6] = {0, 1, 2, 2, 1, 3}; for (uint32_t i = 0; i < n; ++i) std::memcpy(point + 2ull * i, all[i < 3 ? i : 3], 8); for (uint32_t i = 0; i < c; ++i) corner[i] = i < 6 ? two[i] : uint16_t{0}; return 1;
        }
        return 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { Lent.shape = nullptr; return -1; }
}
void fog_back() noexcept { __try { if (fog_there()) { std::memcpy(Lent.point, Lent.old_points, Lent.points * 8ull); std::memcpy(Lent.corner, Lent.old_corners, Lent.corners * 2ull); } } __except (EXCEPTION_EXECUTE_HANDLER) {} Lent.shape = nullptr; }
uint8_t* fog_list() noexcept { __try { return g_base ? *reinterpret_cast<uint8_t**>(g_base + kFogList) : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } }
bool g_fog_works = true;
void fog_tick() // looked at every second; the map's own script may open the fog or hold it still, so the wish is said again
{
    static double last = 0, began = 0; static int told = -1; const double t = now(); if (began == 0) began = t; if (t - last < 1000 && told == static_cast<int>(g_fog)) return; last = t;
    if (!g_fog) { if (!fog_there()) { Call().u(1).u(kFogArea).go(kFogFollows); const int a = fog_away(fog_list()); if (a > 0) { Call().u(0).u(kFogArea).go(kFogFollows); log("[Sculptor] map fog: off, the whole map is clear"); } if (a < 0 && g_fog_works) { g_fog_works = false; log("[Sculptor] map fog: this game keeps it somewhere else"); } } told = 0; return; }
    if (told == 1) return; if (Lent.shape) fog_back(); if (t - began < 30000 && told < 0) return; // the map's script has opened everything by then
    if (borrowed()) Call().u(kFogArea).go(kFogReset); Call().u(1).u(kFogArea).go(kFogFollows); told = 1; log("[Sculptor] map fog: on"); // what was walked on is forgotten: only ever in a borrowed save
}
