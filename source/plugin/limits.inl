// limits.inl, "Open Horizon": no end of the map and no greatest height. The game takes planes away from their pilots, lets the player die and removes things once they are far outside Leonida or very high up; a map of one's own may lie there.
// The original of this idea is ViceUnbound by paulohenriquekavasouza (github.com/paulohenriquekavasouza/viceunbound, MIT licence, see include\VICEUNBOUND-LICENSE.txt): the five places in the game were found there. Read again in game build 1.0.2.1 and written anew for AtlasVI.
// When ViceUnbound itself is there, nothing is done here. Every place is compared with what the game should have there first; one that differs leaves all of them as they are.
#ifndef LIMITS_NAME
#define LIMITS_NAME "[Sculptor]" // who says it in the log: the editor, or AtlasVI Travel
#endif
struct LimitPlace { uint32_t rva; uint8_t before, size; uint8_t is[15], will[4]; const char* what; }; // is: what must stand there, beginning `before` bytes ahead of what is changed
constexpr LimitPlace kLimits[] = {
    {0x05BB0566, 9, 2, {0x48, 0x85, 0xF6, 0x74, 0x2E, 0x48, 0x83, 0xC6, 0x08, 0x89, 0xCF, 0x48, 0x89, 0xF1}, {0x31, 0xFF}, "the end of the map"}, // "how far out is the player" is stored here and nowhere else: it stays 0
    {0x06161B44, 0, 4, {0x00, 0xC0, 0xA8, 0x45}, {0x00, 0x50, 0xC3, 0x47}, "the height where things are removed"}, // 5,400 m, now 100,000 m
    {0x0651C2B4, 4, 4, {0x00, 0x00, 0x80, 0x3F, 0x00, 0x00, 0x00, 0x00}, {0x00, 0x00, 0x80, 0x3F}, "thin air"}, // how much the air carries at 0, 800 and 2,000 m and above: the last was 0
    {0x0018F653, 3, 1, {0x48, 0x85, 0xC9, 0x74, 0x0A, 0x80, 0x79, 0x30, 0x02, 0x0F, 0x84}, {0xEB}, "engines that fade"}}; // "how far above its greatest height is this plane": always 0
constexpr uint8_t kLimitLength[] = {14, 4, 8, 11}; constexpr uint64_t kCeiling = 0x074FC260; constexpr int kCeilingOn = 0x452, kCeilingAt = 0x45C; constexpr float kNoCeiling = 100000.f; // the game's own greatest height for planes, which the height meter shows too
struct { bool on = false, tried = false; uint8_t* ceiling = nullptr; float was = 0; uint8_t flag = 0; double last = 0; } Limits;
bool put_bytes(uint8_t* p, const uint8_t* b, size_t n) { __try { DWORD a = 0, c = 0; if (!VirtualProtect(p, n, PAGE_EXECUTE_READWRITE, &a)) return false; std::memcpy(p, b, n); VirtualProtect(p, n, a, &c); FlushInstructionCache(GetCurrentProcess(), p, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
bool same_bytes(const uint8_t* p, const uint8_t* b, size_t n) { __try { return std::memcmp(p, b, n) == 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
bool limits_away(uint8_t* base) // all of them or none
{
    for (size_t i = 0; i < std::size(kLimits); ++i) if (const LimitPlace& l = kLimits[i]; !same_bytes(base + l.rva - l.before, l.is, kLimitLength[i])) { log(LIMITS_NAME " limits: %s is not where it should be, the game keeps its limits", l.what); return false; }
    for (size_t i = 0; i < std::size(kLimits); ++i) if (!put_bytes(base + kLimits[i].rva, kLimits[i].will, kLimits[i].size)) { log(LIMITS_NAME " limits: %s cannot be changed", kLimits[i].what); while (i--) put_bytes(base + kLimits[i].rva, kLimits[i].is + kLimits[i].before, kLimits[i].size); return false; }
    return true;
}
// The game's world is a box, and it ends 2,700 m up: what is put down higher gets no place. The box stands in the program twice, once as it is written there and once as it was copied at the start; and its height once more as a number of its own, which 22 other places ask, among them the one that makes cars
constexpr uint32_t kWorldTop[] = {0x0615B258, 0x0A9D6098, 0x0615DD3C}; constexpr float kWorldTopIs = 2700, kWorldTopWill = 8000 /* seen in the game with land of 4,400 m, 2026-12-31 */;
bool world_top(uint8_t* base, float z) { static float is = kWorldTopIs; const auto holds = [&](uint32_t at, float v) { return same_bytes(base + at, reinterpret_cast<const uint8_t*>(&v), 4); }; const bool first = holds(kWorldTop[0], is) && holds(kWorldTop[2], is), second = holds(kWorldTop[1], is); if (!first) { log(LIMITS_NAME " the top of the world is not where it should be"); return false; }
    const bool ok = put_bytes(base + kWorldTop[0], reinterpret_cast<const uint8_t*>(&z), 4) && put_bytes(base + kWorldTop[2], reinterpret_cast<const uint8_t*>(&z), 4) && (!second || put_bytes(base + kWorldTop[1], reinterpret_cast<const uint8_t*>(&z), 4)); log(LIMITS_NAME " the top of the world: %.0f m, was %.0f%s%s", z, is, second ? "" : ", its copy is not there yet", ok ? "" : ": IT CANNOT BE CHANGED"); if (ok) is = z; return ok; }
void limits_back(uint8_t* base) { for (const LimitPlace& l : kLimits) put_bytes(base + l.rva, l.is + l.before, l.size); }
void hold_ceiling(uint8_t* p) // scripts of the game set it now and then
{
    __try { if (!p) return; float& v = *reinterpret_cast<float*>(p + kCeilingAt); if (p != Limits.ceiling) { Limits.ceiling = p; Limits.was = v; Limits.flag = p[kCeilingOn] & 2; } if (v != kNoCeiling) v = kNoCeiling; if (!(p[kCeilingOn] & 2)) p[kCeilingOn] |= 2; } __except (EXCEPTION_EXECUTE_HANDLER) { Limits.ceiling = nullptr; }
}
void limits_tick()
{
    if (!Limits.tried) { Limits.tried = true; if (GetModuleHandleW(L"ViceUnbound.asi")) log(LIMITS_NAME " limits: ViceUnbound is there, ours stay out of its way"); else if (g_base && (Limits.on = limits_away(reinterpret_cast<uint8_t*>(g_base)))) log(LIMITS_NAME " limits: no end of the map, no greatest height"); }
    if (Limits.on && now() - Limits.last > 500) { Limits.last = now(); hold_ceiling(at<uint8_t*>(kCeiling)); }
}
void limits_end() // the plugin goes: everything as it was
{
    if (!Limits.on) return; Limits.on = false; limits_back(reinterpret_cast<uint8_t*>(g_base)); __try { if (uint8_t* p = Limits.ceiling) { *reinterpret_cast<float*>(p + kCeilingAt) = Limits.was; p[kCeilingOn] = static_cast<uint8_t>((p[kCeilingOn] & ~2) | Limits.flag); } } __except (EXCEPTION_EXECUTE_HANDLER) {}
}
