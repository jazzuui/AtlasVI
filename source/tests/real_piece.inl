// real_piece.inl: real pieces of the sea floor of a new map (made by the builder, laid out in memory as the game does it) go through a stroke: is their light the builder's own rule afterwards, whatever it was before, and also on a map that can't have rock?
// <folder> piece <world> <h.bin> <a.bin> <p.bin> <x> <y> <half>
struct RealPiece { uint8_t *d = nullptr, *q = nullptr; size_t points = 0; };
bool load_piece(char** a, RealPiece& r)
{
    std::string h, w, p; if (!read_all(wide(a[0]), h) || !read_all(wide(a[1]), w) || !read_all(wide(a[2]), p)) return false; r.points = p.size(); r.d = static_cast<uint8_t*>(VirtualAlloc(nullptr, h.size() + 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); r.q = static_cast<uint8_t*>(VirtualAlloc(nullptr, p.size() + 4096, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)); if (!r.d || !r.q) return false; std::memcpy(r.d, h.data(), h.size()); std::memcpy(r.q, p.data(), p.size());
    for (size_t i = 0; i + 4 <= w.size(); i += 4) { uint32_t o; std::memcpy(&o, w.data() + i, 4); const uint64_t v = get<uint64_t>(r.d, o); put<uint64_t>(r.d, o, v >= 0x60000000 ? reinterpret_cast<uint64_t>(r.q) + v - 0x60000000 : reinterpret_cast<uint64_t>(r.d) + v - 0x50000000); } return true;
}
int real_piece(int n, char** a)
{
    if (n < 10) return 2; g_isle.built = wide(std::string(a[3]) + "\\built"); g_isle.heights = nullptr; g_isle.floor = -60; g_isle.w = g_isle.h = 0; g_open = true; g_hold = true; Tile t{}; t.x = std::strtof(a[7], nullptr); t.y = std::strtof(a[8], nullptr); t.half = std::strtof(a[9], nullptr); t.kind = kTwin; std::vector<uint32_t> first;
    for (int how = 0; how < 3; ++how) { // as the builder makes it; white, as older builders made it; white, on a map that can't have rock
        SetEnvironmentVariableA("ATLASVI_ROCK", how == 2 ? "0" : nullptr); std::string list; const std::wstring lines = wide(std::string(a[3]) + "\\heights.txt"); read_ground_look(); OK(g_ground_look.soft && g_ground_look.counts && g_ground_look.often > 1.9); OK(g_ground_look.known || (how == 2 && !g_ground_look.ready));
        RealPiece r; if (!load_piece(a + 4, r)) return 3; std::vector<Part> f; OK(read_parts(r.d, f) && f.size() == 1); if (f.empty()) return 4; const uint32_t many = f[0].n; const int light = f[0].light; OK(light >= 0 && f[0].mixed >= 0); if (light < 0) return 4; const auto lights = [&] { std::vector<uint32_t> o(many); std::memcpy(o.data(), f[0].points + light, 4ull * many); return o; };
        if (how) for (uint32_t i = 0; i < many; ++i) put<uint32_t>(f[0].points, static_cast<size_t>(light) + 4ull * i, get<uint32_t>(f[0].points, static_cast<size_t>(light) + 4ull * i) | 0xFFFFFF);
        g_change.clear(); g_dug.clear(); g_fit.clear(); g_built.clear(); g_paint.clear(); g_built_paint.clear(); g_stone.clear(); g_built_stone.clear(); g_rock = {}; g_rock_built = {}; struct Live l; Cost c; brush(t.x, t.y, 400, 100); double took = 9e9; for (int k = 0; k < 3; ++k) { const double b = now(); OK(reshape_model(r.d, t, l, c, true)); took = std::min(took, now() - b); }
        const auto is = lights(); double mean = 0; size_t white = 0; for (const uint32_t v : is) { mean += (v & 255) + (v >> 8 & 255) + (v >> 16 & 255); white += (v & 0xFFFFFF) == 0xFFFFFF; } mean /= 3. * many; if (!how) first = is; size_t other = 0; for (size_t i = 0; i < is.size(); ++i) other += (is[i] & 0xFFFFFF) != (first[i] & 0xFFFFFF); std::printf("  %s: %u points, light %.1f, %zu white, %zu other than the builder's, %.2f ms\n", how == 0 ? "as built" : how == 1 ? "white before" : "a map without rock", many, mean, white, other, took); OK(!white && !other && mean > 150 && mean < 200); g_batch.clear();
        VirtualFree(r.d, 0, MEM_RELEASE); VirtualFree(r.q, 0, MEM_RELEASE);
    }
    SetEnvironmentVariableA("ATLASVI_ROCK", nullptr); std::printf("%d right, %d wrong\n", g_good, g_bad); return g_bad ? 1 : 0;
}
