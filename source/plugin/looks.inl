// looks.inl: dirt, gravel, brick and cobblestone as the game itself has them. The game has no road pieces for dirt and gravel: the land's own paint wears other pictures there, and a picture of wheel tracks lies along the road. Its paved streets are pictures of stones that lie along the road.
// A road piece has room for four pictures at a time, and every square has four corners of its own. So a piece that holds such a road wears another paint than a street (dress(), with the functions of dress.inl), and each corner says how much of each picture is seen there, its light, and where it lies in the pictures.
// The edge of a loose road wears the land's own ground, with the land's own light and in the land's own place: where road and land cut each other there is the same grass on both sides, so nobody sees a line.
// The pictures are there only when the start script has named them for the road pieces (door\atlas.ps1) and says so with ATLASVI_ROAD_LOOKS. Without that, when one of them is missing, and in the blueprint, a road looks as it did before. Part of strips.inl; where roads meet: looks_meet.inl
struct Patch;
namespace roadlook {
#if __has_include("../builder-rock/fast/rock.hpp") // the builder that rock.inl takes its rules from: does it say where the land's pictures lie (shade::Laid) and how thick its moss is (shade::moss_at)? Those before 2026-12-31 did not
#if __has_include("../builder-rock/fast/bend.hpp")
#define ATLASVI_LAID
#endif
#elif __has_include("../builder/fast/bend.hpp")
#define ATLASVI_LAID
#endif

enum : uint32_t { None, Dirt, Gravel, Brick, Cobble, Mossy };
bool on = false; bool feel = true; uint32_t version = 0; // on: the pictures are there. feel: tires and feet get to know what a road is made of; a test can leave the pieces as they come. version: another number = all roads are laid anew
uint32_t of(int surface) { return !on ? None : surface == 3 ? Gravel : surface == 4 ? Dirt : surface == 5 ? Brick : surface == kCobbles ? Cobble : surface == kMossy ? Mossy : None; }
constexpr bool paved(uint32_t look) { return look >= Brick; }
constexpr uint32_t kind(int surface, uint32_t look = None, int ground = 0) { return static_cast<uint32_t>(surface) | look << 4 | static_cast<uint32_t>(ground) << 8; } // what a square belongs to: a piece holds only one kind, for it has one paint and its solid twin is of one stuff
constexpr uint32_t look_in(uint32_t kind_) { return kind_ >> 4 & 15; } constexpr int ground_in(uint32_t kind_) { return static_cast<int>(kind_ >> 8 & 3); } constexpr int surface_in(uint32_t kind_) { return static_cast<int>(kind_ & 15); }
// What tires and feet feel, in the order of kSurface: the game's own numbers for a road of asphalt, worn asphalt, concrete, a track of small stones, a track of trodden earth, bricks, cobblestone. They decide about grip, drag, dust and sounds
constexpr uint16_t kStuff[Surfaces] = {0x1C31, 0x313D, 0x0C4E, 0x5C64, 0x3C65, 0x21E2, 0x6AC5, 0x6AC5};
uint64_t felt(uint64_t is, uint32_t kind_) { return feel && is ? (is & ~0xFFFFull) | kStuff[std::clamp(surface_in(kind_), 0, Surfaces - 1)] : is; } // the word for what a solid piece is made of, as it stands in files: its lower 16 bits are this number, the others stay. looks_feel.inl makes of it what the game has in memory

// ---- the pictures and the numbers ----
using Pictures = std::array<uint64_t, 3>; // of one ground: its color, its height, its bumps
constexpr uint32_t kPlaces[4][3] = {{14, 4, 15}, {12, 0, 10}, {9, 5, 11}, {13, 1, 7}}; // where a paint names them: the ground that red counts, green, blue, and the one for what is left
constexpr Pictures kLandPictures[4] = {{0x1DE9B2B6FDED084B, 0xDC0E77720AA10DE2, 0x859FD77D81EC1D56}, {0x51F1FE31267621C0, 0x63938B0F18F177EB, 0xDB09C836D1D00D9B}, {0x5F4F90797712B5D3, 0x3E0C09BC3C53E997, 0x8789371C91F6BDE8}, {0xB9672769AAE6AA3D, 0x729A7B7FE99DDB1A, 0x99552B85441AE464}}; // golden sand, mossy sand, grass, leaves
struct LooseLook { Pictures ground[3]; float across, along, push, covers, reach; float track[3], earth[3], tuft[3]; float uneven, worn; }; // red: thin grass with bare spots, green: earth or small stones, blue: wheel tracks. The tracks' picture lies once across the road and along it, so many metres large, pushed aside so far that its tracks lie where wheels run. reach: so far beside the road its last ground ends. The light of each, and how much it changes from place to place. worn: where roads meet, so much of the tracks' picture is seen in soft spots
constexpr LooseLook kLoose[2] = {
    {{{0x9B5332CC05FEE3F7, 0x685FEEACE6E789E0, 0x9EF5435969DDAC4D}, {0x4DBD264EF25F1F6B, 0x4D8BD2525854BF93, 0x8AF1E57E7F4D1644}, {0xAB54D88554BE6FEB, 0xA7A2643B4EDB7F77, 0x2CDE4C2E2F5968E4}}, 5, 10, 2.4f, 50, 2.1f, {.86f, .71f, .555f}, {.69f, .575f, .445f}, {.84f, .79f, .69f}, .10f, .55f},
    {{{0x2677B523704E9EFA, 0xE1C7BA8DA4A25052, 0x0A5F23FF9E3D67E9}, {0x6CC4DECBD63A8ECB, 0x239E561341E59B20, 0x647C82CCC341E431}, {0xD80AC42D62802226, 0x464E83D17BB36DA0, 0x073B2B05738B9E58}}, 4.1f, 7.2f, 2.1f, 29.5f, 1.9f, {.93f, .85f, .75f}, {.86f, .77f, .67f}, {1, .97f, .92f}, .07f, 0}};
const LooseLook& loose_look(uint32_t look) { return kLoose[look == Gravel]; }
enum Jump { Stays, AnyStone, AnyAcross, Thirds, Zigzag };
struct Paving { // a row of the table: a paved street. Another one is only other numbers
    const char* name; Pictures ground[3]; float size; int courses; float first[2]; Jump jump; bool slanted; float band, bumps; // red: clean stones, green: the same ones dirty or of another color, blue: the band along the edge, so wide. One picture covers size metres and holds so many courses, first: where its first joint lies (across, along). jump: how a row of squares may go on at another place of the picture without breaking the pattern. slanted: laid at 45 degrees
    float color[3], light, spots; int spot; float wheels, edge, edge_spots, edge_from, edge_to; // its light; how much that changes by soft spots (a noise by its number), where wheels run (less), and along the edge (less), from so many metres before it on
    float dirt, dirt_spots; int dirt_spot; float middle, from, to, dirt_edge, dirt_from, rough; float uneven = 0; int close = 0; float deep = .2f; float moss = 0; }; // how much is dirty: everywhere, in spots between the wheel tracks, a little more in the middle of the road; along the edge. uneven: so many metres its stones stand up at most, and close: then a row of points after so many courses, else one after a whole picture. deep: so many times 2 cm lies between the highest and the lowest dot of its relief. moss: more than 0 = its blue ground is moss, and so much of it grows there
constexpr Pictures kSmooth{0xD8C19812B9A1359C, 0xB5068E5EECCB6296};
constexpr Paving kPaving[] = {
    {"cobblestone A", {{0x811A5345704D2AAE, 0xD8C19812B9A1359C, 0xB5068E5EECCB6296}, {0xB4374C681DBF0869, 0xD8C19812B9A1359C, 0xB5068E5EECCB6296}, {0x811A5345704D2AAE, 0xD8C19812B9A1359C, 0xB5068E5EECCB6296}}, 3, 17, {.93f, .017f}, AnyStone, false, 0, 1.2f, {1, 1, 1}, .97f, .10f, 2, .05f, 0, 0, .8f, 0, .04f, .62f, 1, .25f, -.2f, .6f, .7f, .6f, .10f, .045f, 6, .75f},
    {"cobblestone B", {{0x2432F78D5E6D0855, 0xF1FDFEC58B7FA6CB, 0x411E72539A5AC458}, {0x2432F78D5E6D0855, 0xF1FDFEC58B7FA6CB, 0x411E72539A5AC458}, {0x2432F78D5E6D0855, 0xF1FDFEC58B7FA6CB, 0x411E72539A5AC458}}, 3, 12, {0, 0}, Thirds, false, 0, 1.25f, {1.05f, 1, .95f}, .33f, .075f, 3, -.03f, .08f, 0, .8f, 0, 0, 0, 0, 0, 0, 1, 0, .6f, 0},
    {"cobblestone C", {{0x309D6A6F17D54916, 0x12D1476670D0CA9E, 0x009B2D3DD6625F9D}, {0xCE18C9703B56373B, 0x12D1476670D0CA9E, 0x31BEB7B2185222C6}, {0x309D6A6F17D54916, 0x12D1476670D0CA9E, 0x009B2D3DD6625F9D}}, 2.4f, 7, {0, .984f}, AnyAcross, false, 0, 1.3f, {1, 1, 1}, 1.12f, .12f, 5, -.06f, 0, 0, .8f, 0, .12f, .55f, 4, 0, -.4f, .5f, .7f, .7f, 0},
    {"brick A", {{0x1B98A59B7AB90292, 0xAEFD00568F469589, 0x590E4279F27B16C4}, {0x9F33DACED054954E, 0xAEFD00568F469589, 0x590E4279F27B16C4}, {0x4B404ABD1DF6141F, 0x0071E5CC09A983B8, 0x9EF9FF80A5804BBB}}, 3, 1, {0, 0}, Stays, true, .45f, 1.2f, {1, 1, 1}, .95f, .10f, 7, .05f, .10f, 0, 1.2f, .5f, .70f, .55f, 6, 0, 0, 0, 0, .6f, 0},
    {"brick B", {{0xBD32E4FB3A8C9634, 0xA0ABC7D50C0789AB, 0xE2985ADCCD98AAA1}, {0xBD32E4FB3A8C9634, 0xA0ABC7D50C0789AB, 0xE2985ADCCD98AAA1}, {0xBD32E4FB3A8C9634, 0xA0ABC7D50C0789AB, 0xE2985ADCCD98AAA1}}, 2.4f, 20, {0, 0}, Zigzag, false, 0, 1.3f, {.80f, .675f, .62f}, .95f, .16f, 8, .08f, .16f, .12f, .8f, 0, 0, 0, 0, 0, 0, 1, 0, .6f, 0},
    {"brick C", {{0xC73F26E72498CC03, 0x07D9B787D01DE9DA, 0x2C29B020F789E6A4}, {0x23794559C7EB45C8, 0x07D9B787D01DE9DA, 0x52E036C01B1151CB}, {0xC73F26E72498CC03, 0x07D9B787D01DE9DA, 0x2C29B020F789E6A4}}, 2.4f, 22, {0, 0}, AnyAcross, false, 0, 1.2f, {1.03f, 1, .97f}, .76f, .12f, 10, .05f, .10f, 0, .7f, 0, .02f, .30f, 9, 0, .1f, .9f, .22f, .55f, 0},
    {"cobblestone A with moss", {{0x811A5345704D2AAE, 0xD8C19812B9A1359C, 0xB5068E5EECCB6296}, {0xB4374C681DBF0869, 0xD8C19812B9A1359C, 0xB5068E5EECCB6296}, {0x82A45A379EBB61A8, 0x1FD38DAAB26487AC, 0xF0B52A3571129739}}, 3, 17, {.93f, .017f}, AnyStone, false, 0, 1.2f, {1, 1, 1}, .97f, .10f, 2, .05f, 0, 0, .8f, 0, .04f, .62f, 1, .25f, -.2f, .6f, .7f, .6f, .10f, .045f, 6, .75f, .36f}};
constexpr int kBrickIs = 4, kCobbleIs = 0, kMossyIs = 6; // which row of the table these surfaces are. The start script names the pictures of just these
const Paving& paving(uint32_t look) { return kPaving[look == Brick ? kBrickIs : look == Mossy ? kMossyIs : kCobbleIs]; }
#if defined(ATLASVI_TRY) || defined(ATLASVI_TESTS)
float moss_try = 1; // tests: so many times as much moss
#else
constexpr float moss_try = 1;
#endif
constexpr float kOften = 2; // the light of a point times this multiplies the picture, so a light can be more than 1 as well

// ---- small things ----
constexpr float kLit = 4096; const std::array<uint8_t, 4097> kAsPicture = [] { std::array<uint8_t, 4097> o{}; for (size_t i = 0; i < o.size(); ++i) o[i] = static_cast<uint8_t>(255 * shade::as_picture(static_cast<float>(i) / kLit) + .5f); return o; }(); // light, 0 to 1, as the game reads it out of a picture
uint32_t lit(const float* light, float often = kOften) { uint32_t o = 0; for (int k = 0; k < 3; ++k) o |= static_cast<uint32_t>(kAsPicture[static_cast<size_t>(std::clamp(light[k] / often, 0.f, 1.f) * kLit + .5f)]) << 8 * k; return o; }
uint32_t mixed(const float* part) { uint32_t o = 0xFF000000, sum = 0; for (int k = 0; k < 3; ++k) { const uint32_t v = std::min(255 - sum, static_cast<uint32_t>(std::lround(255 * std::clamp(part[k], 0.f, 1.f)))); o |= v << 8 * k; sum += v; } return o; }
float smooth(float v, float a, float b) { v = std::clamp((v - a) / (b - a), 0.f, 1.f); return v * v * (3 - 2 * v); }
float rough(float x, float y, int k) { const float q = static_cast<float>(k); return .6f * ragged(x + 37 * q, y - 53 * q, 5.5f) + .4f * ragged(x + 90 + 11 * q, y - 40 + 7 * q, 2.3f); } // another one for each number
float stain(float x, float y, int k) { const float q = static_cast<float>(k); return .6f * ragged(x + 37 * q, y - 23 * q, 8) + .4f * ragged(x - 11 * q, y + 41 * q, 3.4f); }
float dice(int a, int b) { uint32_t h = 2166136261u; for (const int v : {a, b}) { h = (h ^ static_cast<uint32_t>(v)) * 16777619u; h ^= h >> 13; } return static_cast<float>(static_cast<double>(h * 2654435761u) / 4294967296.0); } // 0 to 1, always the same for the same numbers

// ---- the land beside a road ----
bool old_map = false; // a map that an older version saved keeps the pictures of its land where that version laid them, until its next save, and its moss has no patches (know_land() in looks_meet.inl finds out)
bool old_field(int64_t k) // is it like that in this field of 64 m? The editor knows it of the pieces it has changed: land that came out of the sea since then lies by the present rule in such a map too
{
#ifdef ATLASVI_LAID
    if (!g_ground_look.soft) return false; if (const auto f = g_near.find(k); f != g_near.end()) for (const uint32_t i : f->second) if (const auto l = g_live.find(i); l != g_live.end() && !l->second.parts.empty() && l->second.parts[0].ruled >= 0) return !l->second.parts[0].ruled; return old_map;
#else
    return k == INT64_MIN;
#endif
}
struct Beside_ { int64_t k = 0; bool any = false, old = false; const PaintField *own = nullptr, *built = nullptr; }; Beside_ paint_here; // the field one has just looked at. Only good while nobody paints: forget() before a road is laid
void forget() { paint_here = {}; }
const Beside_& field_at(int i, int j)
{
    const int64_t k = key(down(i), down(j)); if (!paint_here.any || paint_here.k != k) { const auto a = g_paint.find(k), b = g_built_paint.find(k); paint_here = {k, true, old_field(k), a == g_paint.end() ? nullptr : &a->second, b == g_built_paint.end() ? nullptr : &b->second}; } return paint_here;
}
void land_paint(float x, float y, uint8_t (&w)[4]) // how the land is painted at a place: golden sand, mossy sand, grass; the rest is leaves
{
    const int i = static_cast<int>(std::lround(x)), j = static_cast<int>(std::lround(y)); field_at(i, j);
    const size_t n = static_cast<size_t>((j & 63) * 64 + (i & 63)); uint32_t v = paint_here.own ? (*paint_here.own)[n] : 0; if (!(v >> 24) && paint_here.built) v = (*paint_here.built)[n]; const bool sea = !g_isle.heights; const uint32_t much = v >> 24; // land that came out of the sea is golden sand until somebody paints it. What a map that began with land of its own has there is not known here: grass is the best guess
    for (int e = 0; e < 3; ++e) w[e] = static_cast<uint8_t>(((e == (sea ? 0 : 2) ? 255u : 0u) * (255 - much) + (v >> 8 * e & 255) * much + 127) / 255); w[3] = 255;
}
float land_mix(float x, float y, uint8_t (&w)[4]) // the same as the land's own points say it: its moss lies in patches. Returns how thick the moss is there: land_light() wants to know
{
    land_paint(x, y, w);
#ifdef ATLASVI_LAID
    if (!g_ground_look.soft || paint_here.old || !shade::mossy(w)) return shade::kMossHalf; const float thick = shade::moss_at(x, y, 2); shade::patches(w, thick); return thick;
#else
    return 0;
#endif
}
void land_light(float x, float y, float z, const uint8_t* w, float thick, float* o) // the light the land's own points have there, as a factor on the picture
{
    if (!g_ground_look.soft || !g_ground_look.counts) { o[0] = o[1] = o[2] = 1; return; } const shade::Numbers& n = g_ground_look.shade; uint8_t c[3]; shade::Place at_ = shade::place_of(n, x, y, 2); /* moss: only the newer rule has it */ [&](auto& q) { if constexpr (requires { q.moss; }) q.moss = thick; }(at_); shade::light_of(n, at_, shade::over_the_bed(z, -60), w, c, [](float v) { return static_cast<float>(kAsPicture[static_cast<size_t>(std::clamp(v, 0.f, 1.f) * kLit + .5f)]) / 255; });
    static const std::array<float, 256> back = [] { std::array<float, 256> t{}; for (size_t i = 0; i < 256; ++i) { const float v = static_cast<float>(i) / 255; t[i] = v <= .04045f ? v / 12.92f : std::pow((v + .055f) / 1.055f, 2.4f); } return t; }(); for (int e = 0; e < 3; ++e) o[e] = back[c[e]] * n.often;
}
void land_pictures(float x, float y, float z, float* near_, float* wide_) // where the land's two layouts lie there: the builder's own rule, asked where the builder has it, so both change together
{
    const shade::Numbers& n = g_ground_look.shade; const float up = shade::over_the_bed(z, -60);
#ifdef ATLASVI_LAID
    static const shade::Laid plain_; static shade::Laid soft_; static float is[2]{}; if (g_ground_look.soft && (is[0] != n.second[0] || is[1] != n.second[1])) { is[0] = n.second[0]; is[1] = n.second[1]; soft_ = shade::Laid(n, 2); } if (!field_at(static_cast<int>(std::lround(x)), static_cast<int>(std::lround(y))).old) return (g_ground_look.soft ? soft_ : plain_).at(x, y, up, near_, wide_);
#endif
    float dx = 0, dy = 0; const bool s = g_ground_look.soft; const float size = s ? n.second[0] : 1 / .036f, turn = s ? n.second[1] * .01745329f : 0; if (s) { const float fine = n.small[0] * std::clamp((n.small[1] / 2 - 2) / 2, 0.f, 1.f); dx = n.bend[0] * (shade::noise(x, y, n.bend[1], 31) + .33f * shade::noise(x, y, n.bend[1] * .36, 33)); dy = n.bend[0] * (shade::noise(x, y, n.bend[1], 32) + .33f * shade::noise(x, y, n.bend[1] * .36, 34)); if (fine > 0) dx += fine * shade::noise(x, y, n.small[1], 35), dy += fine * shade::noise(x, y, n.small[1], 36); }
    const float u = x + up * dx, v = y + up * dy; near_[0] = u / 512; near_[1] = -v / 512; wide_[0] = (u * std::cos(turn) - v * std::sin(turn)) / size; wide_[1] = -(u * std::sin(turn) + v * std::cos(turn)) / size; // the older rule, as it stood in shade.cpp before 2026-12-31
}
void land_faces(float x, float y, float* o) { o[0] = (height(x - 1, y) - height(x + 1, y)) / 2; o[1] = (height(x, y - 1) - height(x, y + 1)) / 2; o[2] = 1; }
void count_land(float x, float y, float* sum) { uint8_t w[4]; land_mix(x, y, w); const float rest = static_cast<float>(255 - std::min(255, w[0] + w[1] + w[2])); for (int e = 0; e < 3; ++e) sum[e] += static_cast<float>(w[e]) / 255; sum[3] += rest / 255; }
int most_of(const float* sum) { return static_cast<int>(std::max_element(sum, sum + 4) - sum); }
int ground_round(const Node& n) // the land's main ground round a point where roads meet: the roads there and the crossing agree about it
{
    float sum[4]{}, half = 4; for (const Way& w : g_roads.ways) if (w.from == n.id || w.to == n.id) half = std::max(half, w.look.width() / 2); for (int i = 0; i < 16; ++i) { const float a = static_cast<float>(i) * kPi / 8; for (const float r : {half + 3, half + 8}) { const float q = pad(n) ? (n.ring ? n.radius + ring_half(n) : n.turn) + (r > half + 5 ? 5.f : 1.5f) : r; count_land(n.at[0] + std::cos(a) * q, n.at[1] + std::sin(a) * q, sum); } } return most_of(sum);
}

// ---- the points ----
struct Dab { float p[3]{}, u = 0, mix[4]{}, light[3]{}, near_[2]{}, wide_[2]{}; }; // a place on such a road: where it lies, how far to the left of the road's middle, how much of each of the four grounds is seen there and its light, and its place in the land's two layouts
void shares(Dab& d, float r, float g, float b, float rest) { const float all = std::max(1e-6f, r + g + b + rest); d.mix[0] = r / all; d.mix[1] = g / all; d.mix[2] = b / all; d.mix[3] = rest / all; }
struct Edge { float p[3]{}, n[2]{}, s = 0, room = 9, sink = 0, lip = .01f, along = 0; bool shut = false; }; // a place on the outline of a surface: where, which way is out, how far along the outline, how much room there is outside of it. sink: 1: the land itself shall be seen here, so the edge goes down under it. lip: so much lower the edge begins; 0 where something else goes on. shut: another road comes in here, and the edge goes down under that
std::vector<std::array<float, 2>>* seen = nullptr; // while a road is laid: takes the places on its edge where the height and the paint of the land matter, see Watched
constexpr int kRimDabs = 5; // the loose edge: where the road's own ground ends, the ragged line, the last tufts, only land, the steep foot
void rim(const LooseLook& k, const Edge& e, int ground, Dab* o) // the edge of a loose road, from the end of its own ground outwards. All of it comes from the place and the way out alone: a road and a crossing beside each other lay the same
{
    const auto noise_ = [&](float u, int q) { return rough(e.p[0] + e.n[0] * u, e.p[1] + e.n[1] * u, q); }; const float a = -.65f + .45f * noise_(-.4f, 4); float b = std::max(a + .35f, .15f + .85f * noise_(.2f, 5)), c = std::max(b + .45f, 1.05f + .6f * noise_(1, 6)), d = std::max(c + .5f, k.reach + .5f * noise_(2, 3)), foot = d + .22f; if (foot > e.room) { const float f = std::max(.05f, e.room) / foot; b = b > 0 ? std::max(a + .1f, b * f) : b; c *= f; d *= f; foot *= f; } // on the inner side of a bend there is less room
    const float more = 1 + .8f * noise_(.3f, 11), even = 1 + k.uneven * noise_(-.4f, 9), at_[kRimDabs] = {a, b, c, d, foot}; const bool sand = ground == 0; uint8_t w[4]; float sum[4]{};
    for (int i = 0; i < kRimDabs; ++i) { o[i] = {}; o[i].p[0] = e.p[0] + e.n[0] * at_[i]; o[i].p[1] = e.p[1] + e.n[1] * at_[i]; o[i].u = at_[i]; } for (const int i : {2, 3}) count_land(o[i].p[0], o[i].p[1], sum); const float other = std::max(e.sink, 1 - smooth(sum[ground] / 2, .2f, .55f)); // where the land shows another ground than this piece has, its last part goes down and the land itself comes through
    if (k.uneven > .08f) { shares(o[0], .16f, .84f, 0, 0); sand ? shares(o[1], .20f, .62f * std::max(.2f, 2 * more - 1), 0, .18f) : shares(o[1], .62f, .38f * std::max(.2f, 2 * more - 1), 0, 0); sand ? shares(o[2], .10f, .22f * std::max(0.f, 2 * more - 1), 0, .68f) : shares(o[2], .52f, .10f * std::max(0.f, 2 * more - 1), 0, .38f); }
    else { shares(o[0], .12f, .88f, 0, 0); sand ? shares(o[1], .20f, .62f * std::max(.2f, 2 * more - 1), 0, .18f) : shares(o[1], .60f, .40f * std::max(.2f, 2 * more - 1), 0, 0); sand ? shares(o[2], .10f, .24f * std::max(0.f, 2 * more - 1), 0, .66f) : shares(o[2], .55f, .12f * std::max(0.f, 2 * more - 1), 0, .33f); }
    shares(o[3], 0, 0, 0, 1); shares(o[4], 0, 0, 0, 1); const float low = e.shut ? .32f : 0; o[0].p[2] = e.p[2] - e.lip; o[1].p[2] = e.p[2] - .03f - low; o[2].p[2] = e.p[2] - .06f - .15f * other - low; o[3].p[2] = std::clamp(height(o[3].p[0], o[3].p[1]) + .035f - .25f * other, e.p[2] - .85f, e.p[2] + .25f) - low; o[4].p[2] = std::min(std::clamp(height(o[4].p[0], o[4].p[1]) - .45f, e.p[2] - 1.6f, e.p[2] - .1f), o[3].p[2] - .2f);
    for (int e_ = 0; e_ < 3; ++e_) { const float t = k.earth[e_] * even; o[0].light[e_] = t; o[1].light[e_] = (t * 1.04f + k.tuft[e_]) / 2; o[2].light[e_] = k.tuft[e_]; }
    for (int i = 0; i < kRimDabs; ++i) { Dab& q = o[i]; land_pictures(q.p[0], q.p[1], q.p[2], q.near_, q.wide_); if (i == 4) { std::memcpy(q.light, o[3].light, 12); continue; } if (const float m = q.mix[3]; m > 0) { float l[3]; const float thick = land_mix(q.p[0], q.p[1], w); land_light(q.p[0], q.p[1], q.p[2], w, thick, l); for (int e_ = 0; e_ < 3; ++e_) q.light[e_] = q.light[e_] * (1 - m) + l[e_] * m; } }
    if (seen) for (const int i : {2, 3}) seen->push_back({o[i].p[0], o[i].p[1]});
}
struct Lanes { int n = 0; float at_[3]{}, half = .75f, edge = 0; bool middle = false; }; // on one side of the middle: where the middle of each lane's wheel tracks lies, half as wide as they are, where the last lane ends. middle: a lane lies on the road's middle
Lanes lanes_of(const Look& l, bool loose_)
{
    Lanes o; const float slim = std::clamp((3.5f - l.lane) / .9f, 0.f, 1.f), in = loose_ ? .25f * slim : 0; const int many = l.back ? std::max(l.there, l.back) : l.there; const float from = l.back ? l.mid / 2 : 0; if (loose_) o.half = .57f + .18f * (1 - slim); // on a narrow dirt road one drives nearer to the middle
    if (l.back || many % 2 == 0) { const int side = l.back ? many : many / 2; o.n = std::min(side, 3); for (int i = 0; i < o.n; ++i) o.at_[i] = from + (static_cast<float>(i) + .5f) * l.lane - in; o.edge = from + static_cast<float>(side) * l.lane; } else { o.middle = true; o.n = std::min((many + 1) / 2, 3); for (int i = 1; i < o.n; ++i) o.at_[i] = static_cast<float>(i) * l.lane; o.edge = static_cast<float>(many) * l.lane / 2; } return o;
}
constexpr int kDabs = 41; struct Line { std::array<Dab, kDabs> d; int n = 0, own[2]{}; float s = 0, v = 0; bool bare[2]{}, strip = false, back = false; }; // a row of points across a road, from right to left. own: the first and the last one of its own ground, the others are its edge. s: how far along the road, v: where in the picture of its tracks. bare: between the row before and this one the edge is missing on the right, on the left. strip: a planted strip lies in the middle there. back: the picture of the wheel tracks runs against the road: from its end to its beginning
void plain(const LooseLook& k, float x, float y, float* mix, float* light) // ground where nobody has made tracks: at the end of a road, where roads meet. Only a function of the place, so whatever meets there fits
{
    const float worn_ = k.worn * smooth(.7f * ragged(x + 13, y - 29, 7.5f) + .5f * ragged(x - 57, y + 31, 3.1f), -.35f, .6f); mix[0] = mix[3] = 0; mix[1] = 1 - worn_; mix[2] = worn_; const float even = 1 + k.uneven * (rough(x, y, 9) + .5f * ragged(x - 21, y + 47, 13)); for (int e = 0; e < 3; ++e) light[e] = (k.earth[e] + (k.track[e] - k.earth[e]) * worn_) * even; // in soft spots it is driven smooth: with earth alone the small twigs in its picture stand in rows on a large crossing, seen from above
}
int loose_side(const LooseLook& k, uint32_t look, const Look& l, const Row_& r, float g, float tracks, float deep, Dab* o) // the points from the middle to one side (g: 1 left, -1 right) up to where the edge begins. tracks: 0 to 1, how much of the wheel tracks is seen, deep: and how much of their depth
{
    const auto at_ = [&](float u, float* p) { across(r, g * u, 0, p); }; const auto noise_ = [&](float u, int q) { float p[3]; at_(u, p); return rough(p[0], p[1], q); }; const auto patch_ = [&](float u, int q, float wide) { float p[3]; at_(u, p); const float f = static_cast<float>(q); return ragged(p[0] + 31 * f, p[1] - 17 * f, wide); };
    int n = 0; const auto put_ = [&](float u, float z, const float* light, float f) { Dab& d = o[n++]; d = {}; d.u = u; d.p[2] = z; for (int e = 0; e < 3; ++e) d.light[e] = light[e] * f; return &d; }; const auto even = [&](float u) { return 1 + k.uneven * noise_(u, 9); }; const Lanes w = lanes_of(l, true); const float f = r.wide / std::max(.1f, l.width() / 2);
    if (look == Dirt) {
        const float m = .80f + .18f * patch_(.2f, 6, 9), strip = std::max(0.f, .66f * smooth(patch_(0, 12, 13), -.05f, .5f) * (.72f + .5f * noise_(.1f, 15))); const auto mix = [&](Dab* d, float q, float c) { const float a = strip * q; shares(*d, a, (1 - c) * (1 - a), c * (1 - a), 0); }; // grass in the middle, but not everywhere
        mix(put_(0, .02f, k.earth, .97f * even(0)), 1, .18f);
        for (int i = 0; i < w.n; ++i) { const bool mid = w.middle && !i; const float c = mid ? .78f : w.at_[i], h = mid ? .42f : w.half, a = c - h + .14f * noise_(c - h + .12f, 1), b = c + h + .20f * noise_(c + h + .08f, 2); mix(put_(a, .005f, k.earth, even(c - h - .08f)), i ? .3f : .62f, .30f); shares(*put_(a + .30f, -.03f, k.track, even(c - .05f)), 0, 1 - m, m, 0); shares(*put_(std::max(a + .4f, b - .30f), -.03f, k.track, even(c + .35f)), 0, 1 - m, m, 0); shares(*put_(std::max(a + .5f, b + .12f), 0, k.earth, .95f * even(c + .95f)), 0, .88f, .12f, 0); }
    } else {
        const float m = .80f + .2f * patch_(.2f, 6, 11), a = std::max(.3f, w.edge - 1.35f + .15f * noise_(w.edge - 1.6f, 1)), b = std::max(a + .2f, w.edge - .65f + .2f * noise_(w.edge - .7f, 2)); const int parts = std::clamp(static_cast<int>(std::ceil((w.edge - 1.35f) / 3)), 1, 5); // the same for every row of a road
        for (int i = 0; i <= parts; ++i) { const float u = a * static_cast<float>(i) / static_cast<float>(parts); shares(*put_(u, i < parts ? 0 : -.02f, k.track, even(i < parts ? u : w.edge - 1.6f)), 0, 1 - m, m, 0); } shares(*put_(b, .01f, k.earth, even(w.edge - .6f)), 0, .65f, .35f, 0);
    }
    float q[3]; at_(r.wide - .4f, q); const float last = r.wide - .65f + .45f * rough(q[0], q[1], 4) - .15f, have = o[n - 1].u * f, squeeze = have > last ? f * std::max(.1f, last) / have : f; // a road that gets narrower: its lanes too
    for (int i = 0; i < n; ++i) { Dab& d = o[i]; d.u *= squeeze; float t_ = tracks; if (t_ > 0 && t_ < 1) { across(r, g * d.u, 0, q); t_ = std::clamp(t_ + (look == Dirt ? 2.4f * rough(q[0], q[1], 21) : 4.6f * ragged(q[0] + 71, q[1] - 5, 6)) * t_ * (1 - t_), 0.f, 1.f); } /* they don't begin all at once: here a bit sooner, there later */ const float z = d.p[2] * t_ * deep; across(r, g * d.u, z, d.p); d.u *= g; if (t_ < 1) { float m[4], t[3]; plain(k, d.p[0], d.p[1], m, t); for (int e = 0; e < 4; ++e) d.mix[e] = m[e] + (d.mix[e] - m[e]) * t_; for (int e = 0; e < 3; ++e) d.light[e] = t[e] + (d.light[e] - t[e]) * t_; } land_pictures(d.p[0], d.p[1], d.p[2], d.near_, d.wide_); } return n;
}
struct Side { float room = 9, sink = 0; bool open = false, shut = false, bare = false; }; // one side of a row. open: another road goes on there: the surface reaches just to the edge. bare: no edge between the row before and this one
void edge_of(const Row_& r, float g, const Side& q, float tracks, Edge& e) { const float n = std::max(.01f, std::hypot(r.side[0], r.side[1])); across(r, g * r.wide, 0, e.p); e.n[0] = r.side[0] / n * g; e.n[1] = r.side[1] / n * g; e.s = e.along = r.s; e.room = q.room; e.sink = q.sink; e.shut = q.shut; e.lip = .01f * tracks; }
void loose_line(uint32_t look, const Look& l, const Row_& r, float tracks, int ground, const Side (&sides)[2], Line& o, float deep = 1)
{
    if (l.path()) tracks = deep = 0; /* feet leave no wheel tracks */ const LooseLook& k = loose_look(look); static thread_local std::array<Dab, kDabs> side[2]; int many[2]{}; Dab edge[2][kRimDabs]; for (int g = 0; g < 2; ++g) { const float to = g ? 1.f : -1.f; many[g] = loose_side(k, look, l, r, to, tracks, deep, side[g].data()); Edge e; edge_of(r, to, sides[g], tracks, e); rim(k, e, ground, edge[g]); for (Dab& d : edge[g]) d.u = to * (r.wide + d.u); if (sides[g].open) for (int i = kRimDabs - 1; i >= 0; --i) { Dab& d = edge[g][i]; d = edge[g][0]; std::memcpy(d.p, e.p, 12); d.u = to * r.wide; plain(k, d.p[0], d.p[1], d.mix, d.light); land_pictures(d.p[0], d.p[1], d.p[2], d.near_, d.wide_); } }
    o.n = 0; o.s = r.s; for (int g = 0; g < 2; ++g) o.bare[g] = sides[g].bare; for (int i = kRimDabs - 1; i >= 0; --i) o.d[static_cast<size_t>(o.n++)] = edge[0][i]; o.own[0] = o.n - 1; for (int i = many[0] - 1; i > 0; --i) o.d[static_cast<size_t>(o.n++)] = side[0][static_cast<size_t>(i)]; for (int i = 0; i < many[1]; ++i) o.d[static_cast<size_t>(o.n++)] = side[1][static_cast<size_t>(i)]; o.own[1] = o.n; for (const Dab& d : edge[1]) o.d[static_cast<size_t>(o.n++)] = d;
}
static_assert(2 * (1 + 3 * 4 + kRimDabs) <= kDabs);

// ---- the squares ----
uint32_t faces(const float* n) { return faced(0x80000000u, n[0], n[1], n[2], false); }
constexpr uint32_t kEast = 0xE00803FF; // which way the pictures run at a point, for the light on their bumps: so every point of the land and of the blank pieces has it. In the game's own pieces it follows the second layout, and the two layouts have a direction each: pictures that lie along a road must lie in the second one
uint32_t runs(float x, float y, float z = 0) { return faced(0xC0000000u, x, y, z, true); }
void square(Layer& l, const Dab* const (&c)[4], const float (&picture)[4][2], uint32_t way_, const uint32_t (&face)[4], float along, float often = kOften) // seen from above: right behind, right before, left before, left behind
{
    Square s; Soft f{}; s.kind = l.kind; s.along = along; for (int k = 0; k < 4; ++k) { std::memcpy(s.p[k], c[k]->p, 12); std::memcpy(s.u[k], picture[k], 8); f.light[k] = lit(c[k]->light, often); f.mix[k] = mixed(c[k]->mix); f.face[k] = face[k]; std::memcpy(f.near_[k], c[k]->near_, 8); } f.way = way_; s.tint = f.light[0]; s.paint = f.mix[0]; l.soft.push_back(f); s.soft = static_cast<uint32_t>(l.soft.size()); l.q.push_back(s);
}
void turned_up(const float* a, const float* b, const float* c, const float* d, float* o) { float x[3], y[3]; for (int e = 0; e < 3; ++e) x[e] = c[e] - a[e], y[e] = d[e] - b[e]; o[0] = x[1] * y[2] - x[2] * y[1]; o[1] = x[2] * y[0] - x[0] * y[2]; o[2] = x[0] * y[1] - x[1] * y[0]; } // the way a square faces, as long as twice its size
bool nothing(const float* a, const float* b, const float* c, const float* d) { float n[3]; turned_up(a, b, c, d, n); return n[0] * n[0] + n[1] * n[1] + n[2] * n[2] < 1e-6f; }
using Faces = std::vector<std::array<std::array<float, 3>, kDabs>>;
void faces_of(const std::vector<Line>& v, bool closed, Faces& o) // every point faces the middle way of the squares round it, and the two outermost of a loose edge face as the land does: so the edge has the light of the land and is not seen as a dark band. closed: the last row is the first one again
{
    o.assign(v.size(), {}); for (size_t i = 1; i < v.size(); ++i) { const Line &a = v[i - 1], &b = v[i]; for (size_t k = 0; k + 1 < static_cast<size_t>(std::min(a.n, b.n)); ++k) { if (static_cast<int>(k) < a.own[0] ? b.bare[0] : static_cast<int>(k) >= a.own[1] && b.bare[1]) continue; float c[3]; turned_up(a.d[k].p, b.d[k].p, b.d[k + 1].p, a.d[k + 1].p, c); for (size_t e = 0; e < 3; ++e) o[i - 1][k][e] += c[e], o[i][k][e] += c[e], o[i - 1][k + 1][e] += c[e], o[i][k + 1][e] += c[e]; } }
    if (closed && v.size() > 1) for (size_t k = 0; k < kDabs; ++k) for (size_t e = 0; e < 3; ++e) o.front()[k][e] = o.back()[k][e] = o.front()[k][e] + o.back()[k][e];
    for (size_t i = 0; i < v.size(); ++i) { const Line& q = v[i]; for (int k = 0; k < q.n; ++k) { auto& f = o[i][static_cast<size_t>(k)]; const float n = std::hypot(f[0], f[1], f[2]); if (f[2] <= 0 || n < 1e-9f) f = {0, 0, 1}; if (k + 3 <= q.own[0] || k >= q.own[1] + 3) land_faces(q.d[static_cast<size_t>(k)].p[0], q.d[static_cast<size_t>(k)].p[1], f.data()); } }
}
void loose_sheet(Layer& l, const std::vector<Line>& v, uint32_t look, bool closed = false)
{
    static thread_local Faces f; faces_of(v, closed, f); const LooseLook& q = loose_look(look); for (size_t i = 1; i < v.size(); ++i) { const Line &a = v[i - 1], &b = v[i];
        for (size_t k = 0; k + 1 < static_cast<size_t>(a.n); ++k) { const bool in = static_cast<int>(k) >= a.own[0] && static_cast<int>(k) < a.own[1]; if (!in && b.bare[static_cast<int>(k) >= a.own[1]]) continue; const Dab* const c[4] = {&a.d[k], &b.d[k], &b.d[k + 1], &a.d[k + 1]}; if (nothing(c[0]->p, c[1]->p, c[2]->p, c[3]->p)) continue; if (!in) { float n[3], to = 0; turned_up(c[0]->p, c[1]->p, c[2]->p, c[3]->p, n); for (const auto* const q_ : {&f[i - 1][k], &f[i][k], &f[i][k + 1], &f[i - 1][k + 1]}) { const float d = std::max(1e-9f, std::hypot((*q_)[0], (*q_)[1], (*q_)[2])); for (int m = 0; m < 3; ++m) to += (*q_)[static_cast<size_t>(m)] / d * n[m]; } if (n[2] <= 0 || to <= 0) continue; } /* in the tip between two roads its edge folds over itself, under the land */ const uint32_t face[4] = {faces(f[i - 1][k].data()), faces(f[i][k].data()), faces(f[i][k + 1].data()), faces(f[i - 1][k + 1].data())}; float pic[4][2]; uint32_t way_ = kEast;
            if (in) { for (int e = 0; e < 4; ++e) { pic[e][0] = ((b.back ? -c[e]->u : c[e]->u) + q.push) / q.across; pic[e][1] = e == 1 || e == 2 ? b.v : a.v; } const float g = b.back ? -1.f : 1.f; way_ = runs(g * (c[3]->p[0] - c[0]->p[0] + c[2]->p[0] - c[1]->p[0]), g * (c[3]->p[1] - c[0]->p[1] + c[2]->p[1] - c[1]->p[1])); } else for (int e = 0; e < 4; ++e) std::memcpy(pic[e], c[e]->wide_, 8);
            square(l, c, pic, way_, face, a.s); } }
}
constexpr float kConcreteOften = 1.12f; // the light of concrete points counts so many times: g_wall_look
constexpr float kKerbUp = .045f, kKerbWide = .2f, kKerbFoot = .55f, kKerbLight[3] = {.60f, .59f, .565f}; // the kerb beside paving: concrete, just high enough to be seen
void kerb_dab(const float* at_, const float* n, float out_, float up, float shade_, Dab& d) { d = {}; d.p[0] = at_[0] + n[0] * out_; d.p[1] = at_[1] + n[1] * out_; d.p[2] = at_[2] + up; const float t = shade_ * (1 + .10f * ragged(at_[0], at_[1], 4)); for (int g = 0; g < 3; ++g) d.light[g] = kKerbLight[g] * t; d.mix[3] = 1; d.near_[0] = d.p[0] / 512; d.near_[1] = -d.p[1] / 512; }
// Moss: the game's own, as it grows on old stone. The paint shows at every dot the ground that lies highest there, each one's height times its share (.77 in its numbers 96-99: they run into each other, less: the higher one wins). So a small share fills only the joints, a larger one creeps up the stones, and a large one covers them
constexpr float kMossSharp = .50f, kStoneSharp = .68f, kMossSize = 2.2f, kMossLight = 2.1f, kMossTinge[3] = {-.44f, .12f, -.52f}; // how sharp the edges are; one picture of moss covers so many metres; its light; and how much greener everything is where it grows: damp old stones have a green film
float moss_at(const Paving& k, float x, float y, float u, float before, float wheels) // 0 to 1. More along the edge and between the wheel tracks, in patches; where wheels run it stays in the joints. u: metres from the middle of the road, over 8: no road, but a place where some meet
{
    if (k.moss <= 0) return 0; const float patch = stain(x + 200, y - 130, 12), small = ragged(x - 77, y + 19, 1.7f), edge = smooth(-before, -1.5f, 0), calm_ = u > 8 ? .45f : (1 - wheels) * (u < .6f ? 1 : .7f); return std::clamp(k.moss * moss_try + .12f * calm_ - .06f * wheels + .20f * patch + .07f * small + edge * (.18f + .09f * patch), 0.f, .82f);
}
void grown(Dab& d, float moss) // so much of moss over what is there. The paint's sharper edges would shift the shares of clean and dirty stones too: that is taken back here
{
    if (moss <= 0) return; constexpr float sharp = 20 - 19 * std::clamp(1.754386f * (kStoneSharp - .2f), 0.f, 1.f); float most = 0, all = 0; for (const int i : {0, 1, 3}) { d.mix[i] = d.mix[i] > 0 ? std::pow(d.mix[i], 1 / sharp) : 0; all += d.mix[i]; } for (const int i : {0, 1, 3}) d.mix[i] /= all, most = std::max(most, d.mix[i]); const float m = moss * most / (1 - moss + moss * most); for (const int i : {0, 1, 3}) d.mix[i] *= 1 - m; d.mix[2] = m; for (int i = 0; i < 3; ++i) d.light[i] *= 1 + kMossTinge[i] * moss;
}
void kerb_square(Layer& l, const float (&q)[4][3], const float (&n)[4][2], const float (&w)[4][2], const float (&up)[4], const float (&pic)[4][2], const float (&f)[4][3], float x, float y, float along) // n, w: so far outwards and up from each place. up: how much light. f: which way it faces. x, y: the way along the kerb
{
    Dab d[4]; const Dab* const c[4] = {&d[0], &d[1], &d[2], &d[3]}; uint32_t face[4]; for (int m = 0; m < 4; ++m) { kerb_dab(q[m], n[m], w[m][0], w[m][1], up[m], d[m]); if (std::fabs(f[m][2]) < .7f) { const float down_ = kKerbUp - w[m][1]; d[m].near_[0] += f[m][0] * down_ / 512; d[m].near_[1] -= f[m][1] * down_ / 512; } /* down its side the moss runs on, instead of being drawn out */ if (look_in(l.kind) == Mossy) grown(d[m], std::clamp(moss_at(paving(Mossy), d[m].p[0], d[m].p[1], 9, 0, 0) - (up[m] < 1 ? .02f : .12f), 0.f, .8f)); face[m] = faces(f[m]); }
    if (std::fabs(f[0][2]) < .7f) { float t[3], to[3]{}; const auto see = [&] { turned_up(d[0].p, d[1].p, d[2].p, d[3].p, t); }; see(); if (t[2] < 0 && w[0][1] < w[3][1] && w[1][1] < w[2][1]) std::memcpy(d[0].p, d[3].p, 8), std::memcpy(d[1].p, d[2].p, 8), see(); /* upright, where its foot would come to lie behind it: in the tip between two roads */ for (const auto& q_ : f) for (int m = 0; m < 3; ++m) to[m] += q_[m]; if (t[0] * to[0] + t[1] * to[1] + t[2] * to[2] <= 0) return; }
    if (!nothing(d[0].p, d[1].p, d[2].p, d[3].p)) square(l, c, pic, runs(x, y), face, along, kConcreteOften);
}
void kerb(Layer& l, const std::vector<Edge>& e) // along an outline, its outside to the right of the way. n of a place is longer than 1 where two sides meet in a corner. Its two ends are closed
{
    constexpr float in[3][2] = {{0, -.01f}, {0, kKerbUp}, {kKerbWide, kKerbUp}}, out_[3][2] = {{0, kKerbUp}, {kKerbWide, kKerbUp}, {kKerbWide + .05f, -kKerbFoot}}, shade_[3][2] = {{.72f, 1}, {1, 1}, {1, .8f}}; const auto off = [](float u, float z) { return .35f * (u + (u < .1f ? 1.f : .3f) * (.05f - z)); }; // only a third of the picture goes across: its fine grooves would look like corduroy
    for (size_t i = 1; i < e.size(); ++i) { const Edge &a = e[i - 1], &b = e[i]; const float x = b.p[0] - a.p[0], y = b.p[1] - a.p[1];
        for (int k = 0; k < 3; ++k) { float q[4][3], n[4][2], w[4][2], up[4], pic[4][2], f[4][3]; for (int m = 0; m < 4; ++m) { const bool far_ = m == 1 || m == 2, outer = m < 2; const Edge& z = far_ ? b : a; std::memcpy(q[m], z.p, 12); std::memcpy(n[m], z.n, 8); std::memcpy(w[m], outer ? out_[k] : in[k], 8); up[m] = shade_[k][outer]; pic[m][0] = z.s * kWallRepeat; pic[m][1] = off(w[m][0], w[m][1]) * kWallRepeat; f[m][0] = k == 1 ? 0 : k ? z.n[0] : -z.n[0]; f[m][1] = k == 1 ? 0 : k ? z.n[1] : -z.n[1]; f[m][2] = k == 1; } kerb_square(l, q, n, w, up, pic, f, x, y, std::min(a.along, b.along)); } }
    if (e.size() > 1) for (const bool last : {false, true}) { const Edge &z = last ? e.back() : e.front(), &o = last ? e[e.size() - 2] : e[1]; const float x = z.p[0] - o.p[0], y = z.p[1] - o.p[1]; float q[4][3], n[4][2], pic[4][2], f[4][3]; constexpr float w0[4][2] = {{0, -kKerbFoot}, {kKerbWide + .05f, -kKerbFoot}, {kKerbWide, kKerbUp}, {0, kKerbUp}}; float w[4][2]; constexpr float up[4] = {.8f, .8f, 1, 1}; for (int m = 0; m < 4; ++m) { const int j = last ? 3 - m : m; std::memcpy(q[m], z.p, 12); std::memcpy(n[m], z.n, 8); std::memcpy(w[m], w0[j], 8); pic[m][0] = (z.s + w[m][0]) * kWallRepeat; pic[m][1] = w[m][1] * kWallRepeat; f[m][0] = x; f[m][1] = y; f[m][2] = 0; } kerb_square(l, q, n, w, up, pic, f, -y, x, std::min(z.along, o.along)); }
}
// ---- paving ----
int stone_places(const Look& l, float wide, float band, float* o) // from the middle to one side: where a row of paving has points. Between them its light and its dirt run on evenly
{
    const Lanes w = lanes_of(l, false); const float f = wide / std::max(.1f, l.width() / 2), last = wide - (band > 0 ? band : .45f); int n = 0; const auto put_ = [&](float u) { u *= f; if (u > last - .12f || (n && u < o[n - 1] + .08f)) return; o[n++] = u; }; put_(0); if (l.back && l.mid >= 2) put_(l.mid / 2); // the planted strip ends there
    for (int i = 0; i < w.n; ++i) { const float c = w.at_[i]; if (w.middle && !i) { put_(.75f); continue; } if (i) put_((w.at_[i - 1] + c) / 2); else if (c - .75f > .75f && !(l.back && l.mid >= 2)) put_((c - .75f) / 2); put_(c - .75f); if (w.n < 2) put_(c); put_(c + .75f); } o[n++] = last; o[n++] = wide; return n;
}
static_assert(2 * (2 + 3 * 3 + 2) - 1 <= kDabs);
float wheels_at(const Lanes& w, float u, float f) { float o = 0; for (int i = 0; i < w.n; ++i) for (const float g : {-.75f, .75f}) { const float d = (u - (w.at_[i] + g) * f) / .36f; o = std::max(o, std::exp(-d * d)); } return o; }
void stone(const Paving& k, float u, float before, float wheels, Dab& d) // one point of a paved road; its place stands in d already. u: metres from the middle of the road, before: so far before its edge, wheels: 0 to 1, whether they run there
{
    const float x = d.p[0], y = d.p[1], dirty = k.slanted ? k.dirt + k.dirt_spots * stain(x, y, k.dirt_spot) : k.dirt + (k.dirt_spots > 0 ? k.dirt_spots * (1 - wheels) * smooth(stain(x, y, k.dirt_spot) + (u < .6f ? k.middle : 0), k.from, k.to) : 0) + (k.dirt_edge > 0 ? k.dirt_edge * smooth(-before, -k.dirt_from, 0) : 0) + (k.rough > 0 ? k.rough * ragged(x + 50, y, 3.2f) : 0), m = std::clamp(dirty, 0.f, 1.f);
    const float light = k.light + k.spots * stain(x, y, k.spot) - k.wheels * wheels - (k.edge > 0 ? (k.edge + (k.edge_spots > 0 ? k.edge_spots * stain(x, y, 11) : 0)) * smooth(-before, -k.edge_from, -k.edge_to) : 0); d.mix[0] = 1 - m; d.mix[1] = m; d.mix[2] = d.mix[3] = 0; for (int e = 0; e < 3; ++e) d.light[e] = k.color[e] * light; d.near_[0] = x / 512; d.near_[1] = -y / 512; if (k.moss > 0) grown(d, moss_at(k, x, y, u, before, wheels));
}
#ifdef ATLASVI_TRY
float stones_try[4] = {1, -1, -1, -1}; // tests: so many times as uneven; how deep its relief is, the contrast of its heights and its bumps (-1: as the table has them)
#else
constexpr float stones_try[4] = {1, -1, -1, -1};
#endif
float bumpy(const Paving& k, float x, float y) { return k.uneven <= 0 ? 0 : k.uneven * stones_try[0] * std::clamp(.5f + .50f * ragged(x + 211, y - 97, .8f) + .30f * ragged(x - 59, y + 143, 4.2f), 0.f, 1.f); } // so far the stones stand up at this place of the map: every metre another height, and here and there a long dip, as old paving has them. Never under the road's own height: there lies the land
void stone_line(const Paving& k, const Look& l, const Row_& r, float tracks, Line& o, float up_ = 0) // up_: 0 to 1, how much of the unevenness this row has
{
    float u[16]; const int n = stone_places(l, r.wide, k.band, u); const Lanes w = lanes_of(l, false); const float f = r.wide / std::max(.1f, l.width() / 2); o.n = 2 * n - 1; o.s = r.s; o.own[0] = 0; o.own[1] = o.n - 1; for (int i = 0; i < o.n; ++i) { const int q = i - (n - 1); const float v = u[std::abs(q)]; Dab& d = o.d[static_cast<size_t>(i)]; d = {}; d.u = q < 0 ? -v : v; across(r, d.u, 0, d.p); if (up_ > 0 && k.uneven > 0) d.p[2] += up_ * bumpy(k, d.p[0], d.p[1]) * smooth(r.wide - v, 0, 1.1f) * (l.back && l.mid >= 2 ? smooth(v - l.mid / 2 * f, 0, .9f) : 1.f); stone(k, v, r.wide - v, (l.path() ? .85f * std::exp(-(v / .5f) * (v / .5f)) : wheels_at(w, v, f)) * tracks, d); }
}
struct Course { float across_ = 0, along_ = 0; int row = 0; }; // where in the picture the next row of paving begins
void step_on(const Paving& k, Course& c, float along) // after a row: over to another place of the picture where the pattern is the same, so no stain comes back every few metres
{
    const auto whole = [&](int b, int n) { return std::floor(dice(c.row, b) * static_cast<float>(n)); }; const float n = static_cast<float>(k.courses); float x = 0, y = 0; switch (k.jump) { case AnyStone: x = whole(1, k.courses) / n; y = whole(2, k.courses) / n; break; case AnyAcross: x = dice(c.row, 1); y = whole(2, k.courses) / n; break; case Thirds: x = whole(1, 3) / 3; y = whole(2, k.courses) / n; break; case Zigzag: { const float q = whole(1, k.courses); x = q / n; y = (q + 4 * whole(2, k.courses / 4)) / n; break; } case Stays: break; }
    c.across_ = std::fmod(c.across_ + x, 1.f); c.along_ = std::fmod(along + y, 1.f); ++c.row;
}
void stone_picture(const Paving& k, const Course& c, float u, float s, float along, float* o) // u: metres to the left, s: along the road, along: where in the picture that is
{
    constexpr float half = .70710678f; if (k.slanted) { o[0] = half * (s + u) / k.size; o[1] = half * (s - u) / k.size; } else { o[0] = c.across_ + u / k.size; o[1] = along; } for (int e = 0; e < 2; ++e) o[e] /= 1.2f; // the paint counts it 1.2 times
}
void stone_sheet(Layer& l, const std::vector<Line>& v, const Paving& k, int seed, bool closed = false)
{
    static thread_local Faces f; faces_of(v, closed, f); Course c{k.first[0], k.first[1], seed}; for (size_t i = 1; i < v.size(); ++i) { const Line &a = v[i - 1], &b = v[i]; const float m = static_cast<float>(k.courses), to = c.along_ + std::max(1.f, std::round((b.s - a.s) * m / k.size)) / m; const bool strip = a.strip && b.strip; // a whole number of courses: it ends on a joint
        for (size_t q = 0; q + 1 < static_cast<size_t>(a.n); ++q) { const Dab* e[4] = {&a.d[q], &b.d[q], &b.d[q + 1], &a.d[q + 1]}; if ((strip && std::abs(static_cast<int>(2 * q + 1) - (a.n - 1)) < 3) || nothing(e[0]->p, e[1]->p, e[2]->p, e[3]->p)) continue; const uint32_t face[4] = {faces(f[i - 1][q].data()), faces(f[i][q].data()), faces(f[i][q + 1].data()), faces(f[i - 1][q + 1].data())}; float pic[4][2]; const float x = e[3]->p[0] - e[0]->p[0] + e[2]->p[0] - e[1]->p[0], y = e[3]->p[1] - e[0]->p[1] + e[2]->p[1] - e[1]->p[1]; uint32_t way_ = runs(x, y);
            if (k.band > 0 && (q == 0 || q + 2 == static_cast<size_t>(a.n))) { Dab t[4]; const Dab* const p[4] = {&t[0], &t[1], &t[2], &t[3]}; const float g = q ? 1.f : -1.f; for (int j = 0; j < 4; ++j) { t[j] = *e[j]; t[j].mix[0] = t[j].mix[1] = 0; t[j].mix[2] = 1; t[j].light[0] = .92f; t[j].light[1] = .90f; t[j].light[2] = .87f; const bool outer = q ? j >= 2 : j < 2; pic[j][0] = -g * (j == 1 || j == 2 ? b.s : a.s) / 2.75f / 1.2f; pic[j][1] = outer ? .655f / 1.2f : 0; } square(l, p, pic, runs(g * -y, g * x), face, a.s); continue; } // two courses along the edge
            if (k.slanted) way_ = runs(x + y, y - x); for (int j = 0; j < 4; ++j) stone_picture(k, c, e[j]->u, j == 1 || j == 2 ? b.s : a.s, j == 1 || j == 2 ? to : c.along_, pic[j]); const Dab* const p[4] = {e[0], e[1], e[2], e[3]}; square(l, p, pic, way_, face, a.s); } step_on(k, c, to); }
}
// ---- for the files behind this one ----
struct Fine { std::vector<Row_> r; std::vector<size_t> of; }; Fine fine(const std::vector<Row_>& r, uint32_t look); // rows as close together as such a road needs them. of: between which two of the road's own rows (this one and the one before) the squares before each row lie
bool look_patch(const Node& n, const Crossing& c, const Patch& s_, Layer& l); void wears(Layer& l, const Node& n, int top); // looks_meet.inl
bool g_soft_beside = false; struct Around { explicit Around(const Crossing& c); ~Around() { g_soft_beside = false; } Around(const Around&) = delete; Around& operator=(const Around&) = delete; }; // while a crossing is laid where a road of gravel or dirt takes part
float strip_low(uint32_t kind_) { const uint32_t look = look_in(kind_); return look && !paved(look) ? .06f : g_soft_beside ? .045f : .01f; } // so far under a seam lies the strip that closes it: deeper than wheel tracks, and well under an edge that slopes down
uint32_t hall_kind(const Node& n) { const int top = main_top(arms_here(n)); return loose(top) ? kind(2) : kind(top, of(top)); } // of a room inside of a hill: its floor is concrete where the roads are gravel or dirt
}
