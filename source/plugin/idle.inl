// idle.inl: the game's idle view (the camera that begins to wander when one stands still): off, or only after a while of one's own choosing
// The game keeps a list of film cameras. Each one's settings say whether it waits before it begins (+0x10) and for how long, in thousandths of a second (+0x14). The one for standing still waits longest; only waits of 5 s and more are touched, and each one gets its own back.
constexpr uint32_t kDirectors = 0x98C1478, kWaits = 0x5069930 + 0x255; constexpr uint8_t kWaitsIs[] = {0x44, 0x8B, 0x05}, kWaitsCmp[] = {0x44, 0x3B, 0x40, 0x14}; // where the game compares the time that has passed with that number
struct Waiting { uint8_t* at; uint32_t name, was; }; std::vector<Waiting> g_waiting; int g_idle_ok = -1; bool g_idle_told = false;
uint32_t idle_wait(uint32_t was) { if (playing()) return was; if (!S.idle) return UINT32_MAX; const int t = kIdleTimes[std::clamp(S.idle_after, 0, IdleTimes - 1)]; return t ? static_cast<uint32_t>(t) * 1000 : was; } // UINT32_MAX: never
int idle_look(uint8_t** out, int most) noexcept // the settings of all film cameras; -1: this game is another one
{
    __try {
        const auto* const code = reinterpret_cast<const uint8_t*>(g_base + kWaits); if (std::memcmp(code, kWaitsIs, sizeof kWaitsIs) != 0 || std::memcmp(code + 16, kWaitsCmp, sizeof kWaitsCmp) != 0) return -1;
        const uint8_t* const d = *reinterpret_cast<const uint8_t* const*>(g_base + kDirectors); if (!d) return 0; const uint32_t n = *reinterpret_cast<const uint32_t*>(d + 0x27C); const uint8_t* const* const l = *reinterpret_cast<const uint8_t* const* const*>(d + 0x280); if (!l || n > 64) return 0;
        int k = 0; for (uint32_t i = 0; i < n && k < most; ++i) if (l[i]) if (uint8_t* const m = *reinterpret_cast<uint8_t* const*>(l[i])) out[k++] = m; return k;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
bool idle_read(const uint8_t* m, uint32_t* o) noexcept { __try { o[0] = *reinterpret_cast<const uint32_t*>(m); o[1] = m[0x10]; o[2] = *reinterpret_cast<const uint32_t*>(m + 0x14); o[3] = *reinterpret_cast<const uint32_t*>(m + 0x18); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void idle_put(uint8_t* m, uint32_t name, uint32_t v) noexcept { __try { if (*reinterpret_cast<uint32_t*>(m) == name && *reinterpret_cast<uint32_t*>(m + 0x14) != v) *reinterpret_cast<uint32_t*>(m + 0x14) = v; } __except (EXCEPTION_EXECUTE_HANDLER) {} }
void idle_back() { for (const Waiting& w : g_waiting) idle_put(w.at, w.name, w.was); g_waiting.clear(); }
void idle_tick()
{
    static double last = 0; if (g_idle_ok == 0 || !g_base || !g_in_world || (last != 0 && now() - last < 1000)) return; last = now();
    uint8_t* l[64]; const int n = idle_look(l, 64); if (n < 0) { g_idle_ok = 0; log("[Sculptor] the idle view stays as it is: this game has it somewhere else"); return; } if (!n) return; g_idle_ok = 1;
    for (int i = 0; i < n; ++i) {
        uint32_t v[4]; if (!idle_read(l[i], v)) continue; if (!g_idle_told) log("[Sculptor] film camera %08X: waits %s, %u ms before it begins, %u ms before it ends", v[0], v[1] ? "yes" : "no", v[2], v[3]);
        auto w = std::find_if(g_waiting.begin(), g_waiting.end(), [&](const Waiting& q) { return q.at == l[i] && q.name == v[0]; }); if (w == g_waiting.end()) { if (v[1] != 1 || v[2] < 5000 || v[2] > 3600000) continue; g_waiting.push_back({l[i], v[0], v[2]}); w = g_waiting.end() - 1; }
        idle_put(w->at, w->name, idle_wait(w->was));
    }
    g_idle_told = true;
}
