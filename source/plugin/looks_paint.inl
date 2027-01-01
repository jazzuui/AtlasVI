// looks_paint.inl: another paint on a road piece, for the looks of looks.inl. The pictures and settings of its paint are exchanged with the game's own functions (put_on, dress.inl), like calm() does it for concrete and dress.inl for rock.
// Paving: the street's paint with other pictures; its fourth ground stays concrete, for kerbs and walls. Gravel and dirt: the numbers of the land's own paint, three of its grounds exchanged, and the fourth is the land's ground beside the road: so its edge is the same grass or sand as the land.
// What the paint was as a street is kept, and comes back exactly like that. Part of strips.inl
namespace roadlook {
struct Number { uint8_t at_, many; float is; }; constexpr Number kLandNumbers[] = { // the land's paint as the builder makes it, for a map that has no pieces of its own yet. All others are 0
    {0, 1, .5f}, {6, 1, .1f}, {7, 1, .65f}, {13, 1, .2f}, {14, 1, .4f}, {20, 1, .05f}, {21, 1, .65f}, {27, 1, .2f}, {28, 4, 128}, {32, 2, 1}, {36, 2, 2}, {38, 1, 1}, {39, 1, 2}, {52, 1, .5f}, {53, 4, 1}, {58, 1, 1}, {59, 1, 2}, {60, 2, 1}, {64, 1, 1}, {65, 1, 2}, {68, 1, .2f}, {69, 2, .5f}, {71, 1, .35f}, {76, 4, 1}, {80, 4, .5f}, {84, 8, 1}, {96, 1, .65f}, {97, 1, .63f}, {98, 1, .69f}, {99, 1, .61f},
    {112, 4, 1}, {116, 4, 2}, {120, 5, 1}, {129, 1, 1}, {132, 2, .18f}, {135, 1, .18f}, {136, 2, 5}, {139, 1, 5}, {144, 1, 1}, {146, 1, 2}, {156, 2, 19}, {158, 1, 8}, {159, 1, 19}, {161, 1, .8f}, {162, 2, 6}, {165, 1, .8f}, {166, 2, 6}, {169, 1, .8f}, {170, 2, 6}, {173, 1, .8f}, {174, 2, 6}, {183, 1, -1}};
const float* land_numbers() // the settings of this map's own ground, out of the shell its pieces are made from (<world>\ground\piece.bin)
{
    static float o[kNumbers]; static std::wstring of_ = L"?"; if (of_ == g_isle.built) return o; of_ = g_isle.built; std::memset(o, 0, sizeof o); for (const Number& q : kLandNumbers) for (size_t i = 0; i < q.many; ++i) o[q.at_ + i] = q.is; const size_t e = g_isle.built.find_last_of(L'\\'); std::string b; if (e == std::wstring::npos || !read_all(g_isle.built.substr(0, e) + L"\\ground\\piece.bin", b) || b.size() < 1024) return o;
    const auto lead = [&](size_t at_) { uint64_t v = 0; if (at_ + 8 <= b.size()) std::memcpy(&v, b.data() + at_, 8); return v >= 0x50000000 && v - 0x50000000 < b.size() ? static_cast<size_t>(v - 0x50000000) : b.size(); }; const size_t block = lead(lead(lead(lead(0x10) + 0x10)) + 8) + 16; if (block + sizeof o > b.size()) return o; float f[kNumbers]; std::memcpy(f, b.data() + block, sizeof f); for (size_t i = 36; i < 40; ++i) if (f[i] != 1 && f[i] != 2) return o; /* another kind of paint */ std::memcpy(o, f, sizeof o); return o;
}
constexpr bool of_each(size_t s) { return s >= 40 && s < 160 && (s < 112 || s >= 132) && !(s >= 144 && s < 148); } // a group of four numbers from here: one for each of the four grounds
void loose_numbers(uint32_t look, int ground, const float* street, float* o)
{
    const float* const land = land_numbers(); std::memcpy(o, land, 4 * kNumbers); std::memcpy(o + 144, street + 144, 16); const size_t g = static_cast<size_t>(ground); for (size_t s = 40; s < 160; s += 4) if (of_each(s)) o[s + 3] = land[s + g]; for (size_t k = 0; k < 4; ++k) o[172 + k] = land[160 + 4 * g + k]; // the fourth is the land's own ground
    o[36] = o[37] = 1; o[38] = 2; o[39] = land[36 + g]; for (size_t k = 0; k < 4; ++k) o[112 + k] = 1, o[116 + k] = kOften, o[120 + k] = 1, o[100 + k] = o[104 + k] = o[108 + k] = 0; o[124] = 1; o[130] = 0; // earth lies as the map does, the tracks along the road; the light of the points counts, no big soft patches
    for (size_t k = 0; k < 3; ++k) { o[52 + k] = 1; o[68 + k] = .15f; o[88 + k] = 1; o[92 + k] = 0; o[96 + k] = .55f; o[136 + k] = 0; } o[134] = .18f; o[158] = 19; (void)look; // relief as on every road, soft borders between the grounds, nothing glitters
}
#ifndef ATLASVI_TRY
static_assert(kConcreteOften == g_wall_look[0]);
#endif
void paved_numbers(uint32_t look, const float* street, float* o)
{
    std::memcpy(o, street, 4 * kNumbers); const auto is = [](size_t i, float v) { return stones_try[i] >= 0 ? stones_try[i] : v; }; for (size_t k = 0; k < 3; ++k) { o[52 + k] = is(3, 1.2f); o[68 + k] = is(2, .15f); o[84 + k] = is(1, paving(look).deep); o[88 + k] = 1; o[92 + k] = 0; o[96 + k] = .77f; o[100 + k] = o[104 + k] = o[108 + k] = 0; o[112 + k] = 1; o[116 + k] = kOften; o[120 + k] = 1; o[136 + k] = 0; } o[124] = 1;
    if (paving(look).moss > 0) { o[96] = o[97] = o[99] = kStoneSharp; o[98] = kMossSharp; o[38] = 1; for (size_t k = 28; k < 32; ++k) o[k] = 512 / kMossSize; o[86] = .4f; o[118] = kMossLight; } // the moss lies as the map does, not as the stones: so it goes on over their rows
}
bool find(const Pictures& p, uint8_t* (&o)[3]) { for (size_t i = 0; i < 3; ++i) if (o[i] = g_paints.of(p[i]); !o[i]) return false; return true; }
bool all_there() // every picture any of these looks can need. All or none: a road is not dirt here and asphalt there
{
    uint8_t* q[3]; for (const LooseLook& k : kLoose) for (const Pictures& p : k.ground) if (!find(p, q)) return false; for (const Pictures& p : kLandPictures) if (!find(p, q)) return false; for (const int k : {kBrickIs, kCobbleIs, kMossyIs}) for (const Pictures& p : kPaving[k].ground) if (!find(p, q)) return false; return find({g_wall_pictures[0], g_wall_pictures[1], g_wall_pictures[2]}, q);
}
void give_up(const char* why) { if (!on) return; on = false; ++version; log("[Sculptor] roads: %s: gravel, dirt, brick and cobblestone look as before", why); }
struct Kept { const uint8_t* paint; float number[kNumbers]; uint64_t ways[kWays], now_[kWays]; float covers[2]; uint32_t has; }; std::unordered_map<uint64_t, Kept> kept; // pieces that wear such a look, by their numbers: what their paint was as a street's, and the pictures it has now
bool wear(uint64_t piece, uint8_t* m, float* covers, bool fresh, uint32_t kind_) // the paint of a piece for what shall lie in it. fresh: the piece has just come out of its file. False: it can't
{
    const uint32_t look = look_in(kind_), wants = look ? kind_ >> 4 : 0; auto k = kept.find(piece); if (!look && k == kept.end()) return true; if (look && !on) return false; uint8_t* places = nullptr; uint64_t is[kWays]{}; float have[kNumbers];
    if (!m || !g_paints.good || !learn_paint(m) || !numbers_of(m, have) || !careful(&places, m + 16, 8) || !places || !careful(is, places, 8ull * g_form_of_paint.places) || g_form_of_paint.places <= 15) { if (k != kept.end()) kept.erase(k); if (look) give_up("the paint of a piece can't be changed"); return !look; } const uint32_t n = g_form_of_paint.places;
    if (k != kept.end() && (fresh || k->second.paint != m || std::memcmp(is, k->second.now_, 8ull * n) != 0)) { kept.erase(k); k = kept.end(); if (!fresh) { calm(m); if (!numbers_of(m, have) || !careful(is, places, 8ull * n)) return false; } if (!look) return true; } // the game has loaded it again: what we put on is gone, and the game itself has let go of those pictures
    if (k == kept.end()) { if (static bool known = false; !known) { if (!all_there()) { give_up("the game does not have all their pictures"); return false; } known = true; } Kept q{}; q.paint = m; std::memcpy(q.number, have, sizeof have); std::memcpy(q.ways, is, sizeof is); if (covers) std::memcpy(q.covers, covers, 8); k = kept.emplace(piece, q).first; } Kept& q = k->second; if (q.has == wants) return true;
    float number[kNumbers]; uint64_t want[kWays]; std::memcpy(number, q.number, sizeof number); std::memcpy(want, q.ways, sizeof want); if (look) { Pictures of_[4]; const int ground = ground_in(kind_); const bool stones = paved(look); for (size_t e = 0; e < 3; ++e) of_[e] = stones ? paving(look).ground[e] : loose_look(look).ground[e]; of_[3] = stones ? Pictures{g_wall_pictures[0], g_wall_pictures[1], g_wall_pictures[2]} : kLandPictures[ground];
        for (size_t e = 0; e < 4; ++e) { uint8_t* p[3]; if (!find(of_[e], p)) { give_up("a picture is missing"); return false; } for (size_t i = 0; i < 3; ++i) want[kPlaces[e][i]] = reinterpret_cast<uint64_t>(p[i]) | kIsPicture; } if (stones) paved_numbers(look, q.number, number); else loose_numbers(look, ground, q.number, number); }
    if (!put_on(m, places, want, have, number, g_form_of_paint.settings.data(), g_form_of_paint.settings.size(), n)) { g_paints.good = false; kept.erase(k); give_up("A FAULT while the paint of a piece was changed"); return false; }
    if (covers) { covers[0] = !look || paved(look) ? q.covers[0] : 16; covers[1] = !look ? q.covers[1] : paved(look) ? paving(look).size * paving(look).size : std::max(loose_look(look).covers, 31.4f); } // so many square metres a picture covers: by that the game picks how sharp a one it loads
    if (!look) { kept.erase(k); return true; } for (uint32_t i = 0; i < n; ++i) q.now_[i] = get<uint64_t>(places, 8ull * i); q.has = wants; static bool told = false; if (!told) { told = true; log("[Sculptor] roads: the first piece wears its own ground"); } return true;
}
float* covers_of(uint8_t* d) { uint8_t* const x = get<uint8_t*>(d, 0xB0); return x && get<uint16_t>(x, 8) == 4 ? get<float*>(x, 0) : nullptr; } // see asked_for
}
void looks_wanted() // the start script says whether the road pieces' lines name the pictures (ATLASVI_ROAD_LOOKS=1). ATLASVI_ROAD_FEEL=0: tests, the solid pieces stay what they are made of in their files
{
    wchar_t w[4]{}; roadlook::on = GetEnvironmentVariableW(L"ATLASVI_ROAD_LOOKS", w, 4) == 1 && w[0] == L'1' && g_paints.good; w[0] = 0; roadlook::feel = !(GetEnvironmentVariableW(L"ATLASVI_ROAD_FEEL", w, 4) == 1 && w[0] == L'0'); if (roadlook::on) log("[Sculptor] roads: gravel, dirt, brick and cobblestone as the game has them");
}
