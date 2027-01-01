// wind.inl: the wind is not heard while the editor is open. High over the land it drowns everything, and one builds there for hours.
// The game sorts its sounds into groups and has a volume of its own for whoever asks for one of a group: its music and radio use that. We ask for the wind's (weather_wind, weather_wind_base): sea, rain and thunder have other groups and stay. Nothing about the weather itself changes.
constexpr uint32_t kWindGroups[] = {0xD0FFE0FA, 0x79CABA0F}, kMixer = 0x9E585C0, kMixerAsk = 0xF325D0, kMixerSet = 0x51FDAC0; constexpr uint8_t kAskIs[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x8D, 0xB1}, kSetIs[] = {0xC5, 0xFA, 0x10, 0x01, 0xC5, 0xFA, 0x10, 0x59, 0x14, 0xC5, 0xD8, 0x57, 0xE4, 0x8B, 0x44, 0x24};
uint8_t* g_wind_part[2]{}; int g_wind_ok = -1; bool g_wind_off = false; // -1: not asked yet, 0: this game has it somewhere else
int wind_ask() noexcept // 1: the game gave us both volumes
{
    __try {
        if (std::memcmp(reinterpret_cast<const void*>(g_base + kMixerAsk), kAskIs, sizeof kAskIs) != 0 || std::memcmp(reinterpret_cast<const void*>(g_base + kMixerSet), kSetIs, sizeof kSetIs) != 0) return 0;
        void* const mixer = *reinterpret_cast<void* const*>(g_base + kMixer); if (!mixer) return -1; for (int i = 0; i < 2; ++i) if (!g_wind_part[i]) g_wind_part[i] = reinterpret_cast<uint8_t* (*)(void*, uint32_t)>(g_base + kMixerAsk)(mixer, kWindGroups[i]);
        return g_wind_part[0] || g_wind_part[1] ? 1 : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
bool wind_put(float v) noexcept // the same call as the game's own: which volume, how loud, at once, its clock
{
    __try { for (uint8_t* const p : g_wind_part) if (p) reinterpret_cast<void (*)(void*, float, float, uint32_t, uint32_t)>(g_base + kMixerSet)(p + 8, v, 0.f, *reinterpret_cast<const uint32_t*>(p + 4), 0); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; }
}
void wind_tick()
{
    const bool off = g_open && !playing(); if (off == g_wind_off || g_wind_ok == 0 || !g_base || !g_in_world) return;
    if (g_wind_ok < 0) { g_wind_ok = wind_ask(); if (g_wind_ok < 0) return; log(g_wind_ok ? "[Sculptor] the wind has a volume of its own now" : "[Sculptor] the wind stays as it is: this game has its volume somewhere else"); if (!g_wind_ok) return; }
    if (!wind_put(off ? 0.f : 1.f)) { g_wind_ok = 0; log("[Sculptor] the wind's volume could not be set"); return; } g_wind_off = off; log("[Sculptor] the wind is %s", off ? "quiet while the editor is open" : "back");
}
std::vector<Hem> hems_of() // where a tunnel, or a room inside of a hill, lies under the line between two pieces of ground with less than a hem's length of land over it
{
    std::vector<Hem> o; const auto line = [](float x) { return std::fabs(x - kPieceWide * std::round(x / kPieceWide)); };
    for (const Way& w : g_roads.ways) if (has_tunnel(w)) { std::vector<Dot> d = dots(w.p, 1); if (d.size() < 2) continue; rounded(w, d); const float len = std::max(.1f, d.back().s), half = w.look.width() / 2 + w.look.side(); const Level lv = level_of(w); for (const Dot& e : d) if ((line(e.at[0]) < std::fabs(e.side[0]) * half + 1 || line(e.at[1]) < std::fabs(e.side[1]) * half + 1) && kind_at(w, e.s / len) == 2) { const float top = level_z(lv, e.s, len, e.at[2]) + w.look.tall; bool low = false; for (int k = -4; k <= 4 && !low; ++k) low = height(e.at[0] + e.side[0] * half * static_cast<float>(k) / 4, e.at[1] + e.side[1] * half * static_cast<float>(k) / 4) < top + kHem + 1; if (low) o.push_back({e.at[0], e.at[1], top, half}); } }
    for (const auto& [id, h] : g_halls) if (line(h.at[0]) < h.r || line(h.at[1]) < h.r) { (void)id; o.push_back({h.at[0], h.at[1], h.at[2] + h.tall, h.r}); } std::sort(o.begin(), o.end(), [](const Hem& a, const Hem& b) { return std::tie(a.x, a.y, a.top) < std::tie(b.x, b.y, b.top); }); return o;
}
void gates_tick() // the mouths of all tunnels: where one comes, goes or moves, the ground around it is laid again
{
    static double last = 0; if (now() - last < 100) return; last = now(); std::vector<Gate> all; for (const Way& w : g_roads.ways) for (const Gate& g : gates_of(w)) all.push_back(g); if (std::vector<Hem> hems = hems_of(); hems.size() != g_hems.size() || (!hems.empty() && std::memcmp(hems.data(), g_hems.data(), hems.size() * sizeof(Hem)) != 0)) { std::vector<Hem> was = std::exchange(g_hems, hems); was.insert(was.end(), hems.begin(), hems.end()); for (const Hem& h : was) tiles_round(h.x, h.y, h.half + 3, wait_for); } if (all.size() == g_gates.size() && (all.empty() || std::memcmp(all.data(), g_gates.data(), all.size() * sizeof(Gate)) == 0)) return;
    std::vector<Gate> was = g_gates; g_gates = all; was.insert(was.end(), all.begin(), all.end()); for (const Gate& g : was) tiles_round(g.x, g.y, g.half + 8, wait_for); log("[Sculptor] tunnels: %zu mouths", g_gates.size());
}
void wind_back() { if (g_wind_off && g_wind_ok == 1) wind_put(1); g_wind_off = false; }
