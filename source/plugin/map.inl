// map.inl: how far the game's big map reaches round the island (its "border"), and the fog on it. Both belong to the island, so they are kept in its plan
constexpr uint64_t kMapCamera = 0x022C76A0, kSightAt = 0x00ACA62A; constexpr uint8_t kMapCameraStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x68, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x50}, kSightIs[] = {0xC7, 0x44, 0x24, 0x20, 0x00, 0x60, 0xEA, 0x46};
struct MapNumbers { float box[4], zoom; }; constexpr MapNumbers kMapStock{{-12286.f, -9854.f, 5118.f, 13182.f}, .04f}; // the middle may be anywhere in the box; the smallest zoom: 0.04 shows 10.7 km across
bool g_fog = false; std::atomic<bool> g_border{false}; float g_border_km = 24; std::atomic<bool> g_border_works{false};
void* (*g_map_camera)(uint8_t*, float*, const float*) = nullptr; uint8_t* g_map_mine = nullptr; MapNumbers g_map_was{}, g_map_set{}; std::atomic<uint32_t> g_map_changes{0};
MapNumbers map_wanted() { const float x = static_cast<float>(g_isle.x0) + static_cast<float>(g_isle.w) / 2, y = static_cast<float>(g_isle.y0) + static_cast<float>(g_isle.h) / 2, r = g_border_km * 500; return {{x - r, y - r, x + r, y + r}, std::clamp(.04f * 10.7f / g_border_km, .01f, .1f)}; }
void map_camera_numbers(uint8_t* s, bool on) noexcept // runs where the game draws its map: only its own menu's camera is changed, known by the numbers it was given
{
    __try {
        MapNumbers n; std::memcpy(n.box, s + 0x2E0, 8); std::memcpy(n.box + 2, s + 0x2F0, 8); std::memcpy(&n.zoom, s + 0x44C, 4); float least; std::memcpy(&least, s + 0x3A4, 4);
        const bool mine = s == g_map_mine && std::memcmp(&n, &g_map_set, sizeof n) == 0; const MapNumbers want = map_wanted(); const auto put = [&](const MapNumbers& v) { std::memcpy(s + 0x2E0, v.box, 8); std::memcpy(s + 0x2F0, v.box + 2, 8); if (least == n.zoom) std::memcpy(s + 0x3A4, &v.zoom, 4); std::memcpy(s + 0x44C, &v.zoom, 4); ++g_map_changes; };
        if (mine) { if (!on) { put(g_map_was); g_map_mine = nullptr; } else if (std::memcmp(&want, &n, sizeof n) != 0) { put(want); g_map_set = want; } return; }
        const auto is = [&](const MapNumbers& q) { return std::memcmp(q.box, n.box, sizeof n.box) == 0 && std::fabs(q.zoom - n.zoom) < 1e-5f; }; if (!on || !(is(kMapStock) || (g_isle.map_ok && is({{g_isle.map[0], g_isle.map[1], g_isle.map[2], g_isle.map[3]}, g_isle.map[4]})))) return;
        g_map_was = n; g_map_set = want; g_map_mine = s; put(want);
    } __except (EXCEPTION_EXECUTE_HANDLER) { g_map_mine = nullptr; }
}
void* map_camera(uint8_t* s, float* o, const float* in) { if (s) map_camera_numbers(s, g_border.load(std::memory_order_relaxed)); return g_map_camera(s, o, in); }
bool far_sight() // the map's camera climbs high when much is shown, and sees only 30 km: then everything would be gone
{
    __try { auto* const p = reinterpret_cast<uint8_t*>(g_base + kSightAt); if (std::memcmp(p, kSightIs, sizeof kSightIs) != 0) return p[0] == 0xC7 && p[1] == 0x44; DWORD a = 0, b = 0; if (!VirtualProtect(p, 8, PAGE_EXECUTE_READWRITE, &a)) return false; const float v = 120000; std::memcpy(p + 4, &v, 4); VirtualProtect(p, 8, a, &b); FlushInstructionCache(GetCurrentProcess(), p, 8); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void map_changed() { if (!g_unsaved) g_unsaved_since = now(); g_unsaved = true; ++g_touched; }
void tell_border() // where another mod holds the map's camera, it is told what is wished and can do it for us
{
    static double last = 0; static bool told = false; static float km = 0; const bool on = g_border; if (g_border_works || (!on && !told) || (on == told && km == g_border_km && now() - last < 5000)) return;
    last = now(); told = on; km = g_border_km; if (g_host->size < offsetof(vise_host_api_v1, emit_event) + sizeof(g_host->emit_event) || !g_host->emit_event) return; const MapNumbers n = map_wanted(); char t[200]; const int k = on ? std::snprintf(t, sizeof t, "{\"on\":1,\"west\":%.0f,\"south\":%.0f,\"east\":%.0f,\"north\":%.0f,\"zoom\":%.4f}", n.box[0], n.box[1], n.box[2], n.box[3], n.zoom) : std::snprintf(t, sizeof t, "{\"on\":0}");
    static constexpr char name[] = "atlasvi:border"; g_host->emit_event(g_host->ctx, {name, sizeof name - 1}, {t, static_cast<size_t>(k)}, 0);
}
#include "fog.inl"
void map_tick() { tell_border();  static double last = 0; static bool seen_far = false; if (g_border && !seen_far) { seen_far = true; if (!far_sight()) log("[Sculptor] the map's camera keeps its short sight"); } fog_tick(); }
std::string map_text() { char t[160]; std::snprintf(t, sizeof t, "{\"map_fog\": %s, \"border\": %s, \"border_km\": %.0f%s}", g_fog ? "true" : "false", g_border.load() ? "true" : "false", g_border_km, g_scooter < 0 ? "" : g_scooter ? ", \"scooter\": true" : ", \"scooter\": false"); return t; }
