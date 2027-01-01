// looks_feel.inl: what tires and feet feel on a road: grip, drag, dust, and the sounds of tires and steps. Part of strips.inl, behind the solid twins of the road pieces.
// A solid says what it is made of in the lower 16 bits of a word. In its file that is a number made of the material's name (kStuff in looks.inl). While the game loads the solid, it puts the material's place in its own list there instead, and from then on only that place is understood:
// a number as in the files, written into a loaded solid, is no place in the list, and the road feels like DEFAULT. So the game's own function is asked for the place, the way the game asks it for every solid it loads. The marks above these 16 bits stay as they were loaded.
constexpr uint64_t kMaterials = 0x0A9B33C0, kMaterialOf = 0x04FC5330; // the list, and the function: the fifth of the list's own ones
constexpr uint8_t kMaterialOfStart[] = {0x48, 0x89, 0xD0, 0x48, 0x25, 0x00, 0x00, 0xFF, 0xFF, 0x66, 0x85, 0xD2, 0x74, 0x5C, 0x48, 0x8B, 0x89, 0x98, 0x03, 0x00, 0x00};
struct MaterialList { const uint8_t* const* list = nullptr; uint64_t (*of)(const void* list, uint64_t word) = nullptr; } g_materials;
bool find_materials() // false: this is another version of the game
{
    uint8_t b[sizeof kMaterialOfStart]; if (!careful(b, reinterpret_cast<const void*>(g_base + kMaterialOf), sizeof b) || std::memcmp(b, kMaterialOfStart, sizeof b) != 0) return false;
    g_materials = {reinterpret_cast<const uint8_t* const*>(g_base + kMaterials), reinterpret_cast<decltype(g_materials.of)>(g_base + kMaterialOf)}; return true;
}
const uint8_t* materials() noexcept // the list, when the game has made it and this function is really its fifth
{
    __try { const uint8_t* const m = g_materials.list && g_materials.of ? *g_materials.list : nullptr; return m && get<const void*>(get<const uint8_t*>(m, 0), 0x20) == reinterpret_cast<const void*>(g_materials.of) ? m : nullptr; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; }
}
uint64_t as_loaded(uint64_t word) noexcept // a word as it stands in a file, the way the game has it in memory. 0: the game has no such material
{
    const uint8_t* const m = materials(); if (!m) return 0;
    __try { const uint64_t w = g_materials.of(m, word), at_ = w & 0xFFFF; return at_ && at_ < get<uint32_t>(m, 0x18) ? w : 0; } __except (EXCEPTION_EXECUTE_HANDLER) { return 0; }
}
const char* material_name(uint64_t word, char (&o)[48]) noexcept // of a word as it is in memory
{
    const uint8_t* const m = materials(); std::strcpy(o, "?"); if (!m) return o;
    __try { const uint64_t at_ = word & get<uint64_t>(m, 0x10) & 0xFFFF; if (at_ >= get<uint32_t>(m, 0x18)) { std::strcpy(o, "no place in the list, so DEFAULT"); return o; } const char* const n = get<const char*>(get<const uint8_t*>(m, 0x20) + at_ * get<uint32_t>(m, 0x1C), 0x18); size_t i = 0; for (; n && n[i] && i < 47; ++i) o[i] = n[i]; o[i] = 0; } __except (EXCEPTION_EXECUTE_HANDLER) { std::strcpy(o, "?"); }
    return o;
}
void solid_feel(Solid& s, const Laid& l) // after each time its squares were written: the game may have loaded it afresh
{
    if (static bool looked = false; !looked && !g_materials.of) { looked = true; if (!find_materials()) log("[Sculptor] roads: the game's list of materials is not where it was: tires and feet feel the same on all roads"); }
    const uint64_t is = l.q.empty() ? 0 : solid_stuff(s, 0); if (!is) return; if (is != s.wrote) s.loaded = is; if (!roadlook::feel) return;
    const uint64_t to = as_loaded(roadlook::felt(is, l.q.front().kind)); if (!to) return; if (to != is) solid_stuff(s, to); s.wrote = to;
    if (static bool told = false; !told) { told = true; char a[48], b[48]; log("[Sculptor] roads: the first solid piece feels like %s now (%016llx), it was loaded as %s (%016llx)", material_name(to, a), static_cast<unsigned long long>(to), material_name(s.loaded, b), static_cast<unsigned long long>(s.loaded)); }
}
void tell_materials() // tests: what the solid twins were made of when the game had loaded them, before anything was written, and what they are made of now. This changes nothing
{
    if (!g_materials.of) find_materials(); const uint8_t* const m = materials(); char a[48], b[48]; const auto hex = [](uint64_t w) { return static_cast<unsigned long long>(w); }; log("[Sculptor] materials: %s, %u in it; roads %s", m ? "the list is there" : "NO LIST", m ? get<uint32_t>(m, 0x18) : 0, roadlook::feel ? "get their own" : "keep what is in the files");
    for (int i = 0; i < Surfaces; ++i) { const uint64_t w = as_loaded(static_cast<uint64_t>(roadlook::kStuff[i])); log("[Sculptor] materials: %s, %04x in a file, is place %llu, %s", kSurface[i].name, static_cast<unsigned>(roadlook::kStuff[i]), hex(w & 0xFFFF), w ? material_name(w, a) : "NOT KNOWN"); }
    int told = 0; for (Solid& s : g_solids) if (s.state == 2 && told < 6) { const uint64_t is = solid_stuff(s, 0); if (!is) continue; ++told; log("[Sculptor] twin %016llX: loaded as %016llx, place %llu, %s; now %016llx, place %llu, %s", hex(s.tile.number), hex(s.loaded ? s.loaded : is), hex((s.loaded ? s.loaded : is) & 0xFFFF), material_name(s.loaded ? s.loaded : is, a), hex(is), hex(is & 0xFFFF), material_name(is, b)); }
}
