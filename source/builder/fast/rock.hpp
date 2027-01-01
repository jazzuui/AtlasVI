// rock.hpp: rock on steep land. The builder (rock.cpp) and AtlasVI's editor (while land is being raised) ask the same functions, so nothing jumps when a map is saved.
// A piece of ground with rock in it has the ground as always as its first part, and one part more for each kind of rock in it. All parts have all points and all triangles, in the same
// order; a triangle that a part does not show is a point there. So the border can be moved while the game runs, and no list ever changes its size.
// The paint of a rock part is one of the ground's family: two of its four grounds are the ground's two that matter most beside the rock, the other two are both the same rock.
// The paint has two layouts of pictures (list 28 and list 29), and each ground reads one of them. Seen from above a picture is pulled long down a steep face. So one of the two rocks reads
// layout 1 and the other layout 2, and these are WALL layouts: metres along one diagonal of the map, and metres of height. Layout 1 runs along one diagonal, layout 2 along the other, and every
// point shares its rock between the two by the way its face looks: every wall has a layout that runs along it. Only beside the grounds one of the two shows everything from above, for them.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
namespace rock {
constexpr int kKinds = 6;                       // grey, brown, sandstone, slate, massive, craggy
constexpr float kSoft = 6, kWall = 12;          // over how many degrees the rock comes in; metres one rock picture covers on a wall
constexpr double kWall2 = 19, kTilt1 = .32, kTilt2 = -.24; // layout 2 shows the rock larger than layout 1 (kWall), and the two are tilted against each other: where both show, no repeat of the picture meets itself
// The wall layouts are pushed about by up to kBend metres, in waves of kBendWave metres, each layout by waves of its own: else the rock's layers stand like rows of bricks on a big face.
// The waves know the height as well as the place (2026-12-31): before that every repeat of a picture stood straight over the one below it, and from afar a high wall was full of columns
constexpr double kBend = 11, kBendWave = 65;
constexpr double kLead = 2.5;                   // where a wall suits both layouts, one or the other leads by up to so much (as a power of e), in patches of 12 and of 41 metres
constexpr double kEven = .85;                   // so much of a picture's own slow light and dark is taken out by the light of the points: the same blobs every 12 metres are what the eye finds first
constexpr int kTrace = 12;                      // of 255: a ground with so little of a point may lie as it wants, nobody sees it
constexpr int kTinyArea = 12;                   // points: where walls turn, an area this small goes with the bigger one beside it
constexpr double kDiagonal = .7071067811865476;
// Rock that lies (it rises less than 45 degrees; painted by hand, mostly) shows its picture from above: a wall layout would be smeared there. Until 2026-12-31 it took the layout of the grass beside it, a picture every 4 m: that stood in rows.
// Now layout 1 lies there in patches, each turned another way, and layout 2 larger and bent in one piece: it shows where the patches meet
constexpr double kLying = 1, kLyingClose = 1.43, kPatch = 26, kPatchEdge = 4, kTop1 = 17, kTop2 = 26.35; constexpr int kClose = 3; // kLying: metres up for a metre across; kLyingClose: the same for up to kClose points beside the grounds (55 degrees); kPatch: metres from the middle of one patch to the next; kPatchEdge: over how many metres a patch goes out at its edge; kTop1, kTop2: metres one rock picture covers in layout 1 and in layout 2
constexpr double kSheer = 1.96, kSuits = .02; constexpr int kTinyLying = 100, kSmallWall = 2400, kLedge = 5; constexpr float kStillLies = 1.6f; // square metres: rock that lies on so few is shown as the wall round it; a wall as small as this in rock that lies is shown from above too, up to 58 degrees. kLedge, metres: rock that lies along a wall and is narrower than that is the wall's.
constexpr double kTopTurn1 = .49, kTopTurn2 = -.87, kPatchTurn = .6; // how far the layouts from above are turned (radians); a patch is turned as the land round it is, and by as much as kPatchTurn to either side of that: so layers run on over a big face, and break
struct Kind { double tint[3], warm[3], afar[3]; }; // what multiplies the rock's picture (red, green, blue) where it is coolest and where it is warmest; and what golden sand has to be multiplied with to look like this rock from afar (the mean light of the two pictures: the sand has .654 .458 .236)
inline const Kind& kind_of(int k)
{
    static const Kind all[kKinds] = {
        {{1.0, 1.0, 1.0}, {1.0, 1.0, 1.0}, {0.338, 0.485, 0.92}}, // grey
        {{1.12, 1.03, 0.92}, {1.42, 1.15, 0.93}, {0.361, 0.39, 0.53}}, // brown: warm by itself. The game lays a picture over it, five times as large as the rock's: that one ended at every piece of ground (2026-12-30)
        {{1.0, 0.96, 0.9}, {1.0, 0.96, 0.9}, {0.601, 0.701, 1.088}}, // sandstone
        {{1.0, 1.0, 1.0}, {1.0, 1.0, 1.0}, {0.201, 0.289, 0.531}}, // slate
        {{1.0, 1.0, 1.0}, {1.0, 1.0, 1.0}, {0.622, 0.834, 1.436}}, // massive
        {{1.0, 1.0, 1.0}, {1.0, 1.0, 1.0}, {0.529, 0.743, 1.229}}, // craggy
    };
    return all[k >= 0 && k < kKinds ? k : 0];
}

// ---- how much of a point is rock: 0 to 255

inline int reach(int step) { return std::max(2, step); } // how steep is asked over so many metres to each side: over a piece's own step, so that a piece for afar asks about the land it can show
inline int by_itself(double east, double north, int step, double steep) // how many metres the land rises to the east and to the north, from reach() before the point to reach() behind it; from how many degrees on it is rock
{
    const double s = std::atan(std::hypot(east, north) / (2. * reach(step))) * 57.29577951308232; return static_cast<int>(255 * std::max(0., std::min(1., (s - steep) / kSoft + .5)));
}
// A map that began with land of its own (hills, cliffs): there steep land is rock only where the user has changed it, more and more up to kMoved metres. What stood there before keeps its look, and a piece of ground nobody touched goes on beside a changed one without an edge
constexpr double kMoved = 2;
inline int where_moved(int itself, double metres) { return static_cast<int>(itself * std::min(1., std::abs(metres) / kMoved)); }
struct Shown { uint8_t kind = 0, much = 0; };
// A place's number has two halves. The lower four bits are what was painted by hand: 0 = nothing, 1 to kKinds = this kind of rock, 15 = no rock here, however steep it is.
// The upper four are which rock the place has by itself (1 to kKinds): written down when another one was picked for the map's steep land, so that the rock that is there stays as it is. 0: the map's
constexpr uint8_t kNoRock = 15;
inline int own_of(uint8_t number, int own) { const int o = number >> 4; return o >= 1 && o <= kKinds ? o - 1 : own; }
inline Shown shown(int itself, int own, uint8_t hand, uint8_t much) // itself: by_itself(); own: the map's kind; hand, much: the place's number, and how much was painted there
{
    own = own_of(hand, own); hand &= 15; if (!hand || !much) return {static_cast<uint8_t>(own), static_cast<uint8_t>(itself)};
    const int rest = (itself * (255 - much) + 127) / 255; if (hand == kNoRock || hand > kKinds) return {static_cast<uint8_t>(own), static_cast<uint8_t>(rest)};
    return {static_cast<uint8_t>(much > rest ? hand - 1 : own), static_cast<uint8_t>(std::min(255, much + rest))};
}

// ---- light and dark

inline double scatter(int i, int j, uint32_t k)
{
    uint32_t h = static_cast<uint32_t>(i) * 374761393u + static_cast<uint32_t>(j) * 668265263u + k * 2246822519u; h = (h ^ h >> 13) * 1274126177u; return static_cast<double>((h ^ h >> 16) & 0xFFFF) / 65535.;
}
inline double noise(double x, double y, uint32_t k) // soft, 0 to 1, one hump a unit of x and y; the same at the same place of the world in every piece
{
    const double fx = std::floor(x), fy = std::floor(y); const int i = static_cast<int>(fx), j = static_cast<int>(fy); double u = x - fx, v = y - fy; u = u * u * (3 - 2 * u); v = v * v * (3 - 2 * v);
    const double a = scatter(i, j, k), b = scatter(i + 1, j, k), c = scatter(i, j + 1, k), d = scatter(i + 1, j + 1, k); return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
inline int as_picture(double v) // a light as the game reads a picture's colour, 0 to 255
{
    v = std::max(0., std::min(1., v)); v = v <= .0031308 ? 12.92 * v : 1.055 * std::pow(v, 1 / 2.4) - .055; return static_cast<int>(std::max(0., std::min(255., 255 * v + .5)));
}
inline double low_dark(double z) { return .62 + .38 * std::max(0., std::min(1., (z - .2) / 1.8)); } // wet and dark just over the sea
// the light of a rock point, about .55 to 1.2: wide light and dark areas over a mountain, patches of a few steps, and dark runs down the faces (thin sideways, long downwards) as water leaves them.
// Only a function of the place: the same in every piece and while land is raised
inline double rock_light(double X, double Y, double z)
{
    const double a = X + .8 * z, b = Y - .6 * z, c = X - .6 * z, d = Y - .8 * z, wide = noise(a / 71, b / 71, 21) - .5, mid = noise(c / 19, d / 19, 7) - .5, fine = noise(a / 4.7, b / 4.7, 8) - .5;
    const double sway = 5 * noise(d / 23, c / 23, 26), run = .5 * (noise((X + .37 * Y + sway) / 5.3, z / 47, 22) + noise((Y - .41 * X - sway) / 5.9, z / 41, 23)), stain = std::max(0., run - .52) / .48; // 0 on most of a face, up to 1 in a run
    const double pale = std::max(0., noise(a / 7.3, b / 7.3, 24) - .62) / .38; // here and there a paler, weathered patch
    return (.90 + .34 * wide + .26 * mid + .10 * fine) * (1 - .30 * stain) * (1 + .16 * pale);
}
inline double shade_at(double x, double y, double z) { return rock_light(x, y, z) * low_dark(z); } // the rock's own light and dark
constexpr double kOften = 2;                     // the light of a point counts twice for a rock (rock.py, paint()), so it can make the picture lighter too
// The slow light and dark inside each rock picture: waves of up to 4 to a picture, against its mean, in thousandths (cosine, sine; first those only along it, then row by row). Measured, 2026-12-31
inline constexpr int16_t kSlow[kKinds][48] = {
    {-16,-7,-5,36,-1,22,3,-7,21,-48,13,-28,-19,40,110,94,26,-41,18,28,-37,-35,23,-18,19,5,3,-23,67,185,12,6,-37,-7,-41,9,3,-15,-31,28,30,96,-14,25,-8,1,33,55},
    {-51,79,27,-29,11,-20,-46,11,-3,44,17,35,26,61,-46,34,29,-16,-11,32,-23,-5,-12,-9,-15,24,-6,3,-18,-20,-4,37,-18,0,-11,-4,-34,-6,20,-33,4,8,7,-15,-6,-29,54,-1},
    {-50,-73,62,51,-56,8,20,39,-5,14,18,-13,-39,74,81,-59,-37,-74,-10,-7,-30,-4,0,-9,-13,-12,4,77,-28,-4,38,-32,-38,-38,21,17,-20,20,3,31,-7,-6,-32,-22,0,25,67,12},
    {-22,-61,-30,-43,-30,-43,63,-27,37,4,13,-8,35,-28,23,-40,-14,-113,-3,8,-49,55,-41,42,-45,-81,13,-37,-7,-1,-30,42,101,-3,62,-12,-37,-3,-53,-15,33,-9,50,-39,56,17,-14,-23},
    {-91,-36,-30,23,-5,19,-65,-33,32,46,4,-14,-47,-53,-26,98,12,5,-13,38,29,-54,-40,31,-66,-15,-48,86,56,-2,-78,-30,37,53,23,-40,67,20,19,-36,-17,38,49,53,4,-30,28,-35},
    {16,-4,17,2,-8,10,0,-27,19,8,22,7,-34,50,-88,49,-4,0,-21,1,10,-9,-5,-8,-2,-2,8,-49,9,-48,-19,-67,4,11,42,-5,-14,7,-5,-6,-24,7,4,36,-34,-19,-7,14}};
class OwnLight {
    std::array<std::array<float, 33 * 33>, kKinds> of_{};
public:
    OwnLight()
    {
        std::array<double, 32> c{}, s{}; for (size_t i = 0; i < 32; ++i) { c[i] = std::cos(6.283185307179586 * static_cast<double>(i) / 32); s[i] = std::sin(6.283185307179586 * static_cast<double>(i) / 32); }
        for (size_t k = 0; k < kKinds; ++k) for (int y = 0; y <= 32; ++y) for (int x = 0; x <= 32; ++x) { double v = 0; const int16_t* w = kSlow[k]; for (int j = 0; j <= 4; ++j) for (int i = j ? -4 : 1; i <= 4; ++i) if (i * i + j * j <= 16) { const size_t o = static_cast<size_t>((i * x + j * y) & 31); v += w[0] * c[o] + w[1] * s[o]; w += 2; } of_[k][static_cast<size_t>(33 * y + x)] = static_cast<float>(v / 1000); }
    }
    double at(int kind, double u, double v) const // how much lighter than its mean the picture is round there; u and v in pictures
    {
        u = 32 * (u - std::floor(u)); v = 32 * (v - std::floor(v)); const int x = std::min(31, static_cast<int>(u)), y = std::min(31, static_cast<int>(v)); const double a = u - x, b = v - y; const float* const q = &of_[static_cast<size_t>(kind)][static_cast<size_t>(33 * y + x)];
        return (q[0] * (1 - a) + q[1] * a) * (1 - b) + (q[33] * (1 - a) + q[34] * a) * b;
    }
};
inline const OwnLight& own_light() { static const OwnLight all; return all; }
inline std::array<int, 3> colour_at(int kind, double x, double y, double z, double own = 0) // the light of a rock point, as the game keeps it; own: how much lighter than its mean the picture is there
{
    const Kind& q = kind_of(kind); const double shade = shade_at(x, y, z) / (1 + kEven * own), warm = noise(x / 26 + z / 31, y / 26 - z / 29, 25); std::array<int, 3> o{}; for (size_t e = 0; e < 3; ++e) o[e] = as_picture(shade * (q.tint[e] + (q.warm[e] - q.tint[e]) * warm) / kOften); return o;
}
inline uint32_t blend(uint32_t was, const int (&c)[3], int much) // colours, 0 to 255 each; the fourth number stays
{
    uint32_t o = was & 0xFF000000u; for (int e = 0; e < 3; ++e) o |= ((was >> 8 * e & 255) * static_cast<uint32_t>(255 - much) + static_cast<uint32_t>(c[e]) * static_cast<uint32_t>(much) + 127) / 255 << 8 * e; return o;
}

// ---- the cut

struct Lists { const uint32_t *light, *mix; const float *near_, *wide; }; // what the ground's points know: lists 24, 25, 28 and 29 (two numbers a point in the last two)
struct Ground { int n; const float* xyz; double x, y; int step; Lists l; const Shown* rock; const float* rises; int triangles; const uint16_t* corners; int own = 0; float near_by = 0; }; // xyz: places inside the piece, x y: its middle in the world, step: metres from point to point. rises: as by_itself() takes them, two numbers a point. corners: three a triangle. own: so many of the points, the first ones, are the piece's; the rest is land round it (Margin). 0: all of them. near_by: so many metres from the middle, to the east and to the north, the layouts are asked for
struct Part { int kind = 0; int keep[2]{0, 2}, rocks[2]{1, 3}; bool set = false; std::vector<uint32_t> light, mix; std::vector<float> near_, wide; }; // keep: the two grounds that stay; rocks: the two places that are rock, reading layout 1 and layout 2. set: keep and rocks are given (the piece is in the game already)

// which part shows each triangle: 0 = the ground, 1 to 4 = the rock of that kind. A triangle with rock at one corner is a rock triangle; of two kinds the stronger one gets it. Returns a bit for each kind there is
inline uint32_t sort_out(const Ground& g, uint8_t* of)
{
    uint32_t kinds = 0; for (int t = 0; t < g.triangles; ++t) { const uint16_t* const c = g.corners + 3 * t; Shown s; for (int e = 0; e < 3; ++e) if (g.rock[c[e]].much > s.much) s = g.rock[c[e]]; of[t] = s.much ? static_cast<uint8_t>(s.kind + 1) : 0; if (s.much) kinds |= 1u << s.kind; } return kinds;
}
// Pictures lie in two layouts. In a part with rock layout 1 is the rock's alone, a wall layout from edge to edge: seen from above a steep face would be smeared. The picture that the game lays over all of a rock always reads layout 1, so that one must never be torn (thin lines, 2026-12-30).
// Layout 2 is the one of the two grounds that stay (rock.py, paint()): beside them it shows everything as seen from above, just as the ground's own part does. A ground that reads layout 1 there finds the same places in layout 2 here. Two grounds that read different ones there: both lie as in layout 1.
constexpr double kTimes1 = 128;                  // the game shows layout 1 so many times as often as its numbers say, layout 2 once
inline int ground_layout(const int (&layout)[4], const int (&keep)[2]) { return layout[keep[0]] == layout[keep[1]] ? layout[keep[0]] : 1; }
inline double diagonal(int which, double X, double Y) { return (which == 1 ? X - Y : X + Y) * kDiagonal; } // metres along the diagonal of the map that a wall layout runs along
struct Laid { double turn, lead, edge, wide, lean; }; // of each kind: by how much a patch may be turned to either side (radians), how much layout 1 leads in it, over how many metres it goes over into layout 2, how wide a patch is, and how far layout 2 is turned
constexpr Laid kLaid[kKinds] = {{.7, 6, 2, 24, .9}, {1.5, 6, 2, 18, .7}, {.14, 1, 4, 20, 0}, {1.1, 1, 4, 20, 0}, {1.1, 1, 4, 20, 0}, {1.1, 1, 4, 20, 0}}; // the grey one stands in straight bands: with much of it turned one sees no rows. Sandstone has layers, and may show them
// a place on the rock's pictures: so many metres along a wall (way), and up. Both are bent a little
inline void on_wall(int which, int kind, double way, double X, double Y, double z, double small, float* to)
{
    const uint32_t own = which == 1 ? 0u : 70u; way += kBend * (2 * noise((X + 1.04 * z) / kBendWave, (Y - .78 * z) / kBendWave, 11 + own) - 1);
    const double up = z + kBend * (2 * noise((X - .78 * z) / (1.2 * kBendWave), (Y - 1.04 * z) / (1.2 * kBendWave), 12 + own) - 1) + (which == 1 ? kTilt1 : kTilt2) * way, one = small / (which == 1 ? kWall * kTimes1 : kWall2);
    const double lean = which == 1 ? 0 : kLaid[kind].lean, c = std::cos(lean), s = std::sin(lean); to[0] = static_cast<float>((way * c + up * s) * one); to[1] = static_cast<float>((way * s - up * c) * one);
}
// the patches of rock that lies. edge: metres from this place to where the next patch begins
struct Patch { int i = 0, j = 0; double x = 0, y = 0, edge = 0; };
inline Patch patch_at(double X, double Y, double wide = kPatch)
{
    const double x = (X + 3.2 * (2 * noise(X / 9, Y / 9, 48) - 1)) / wide, y = (Y + 3.2 * (2 * noise(X / 9, Y / 9, 49) - 1)) / wide, fx = std::floor(x), fy = std::floor(y); Patch o; double best = 99, next = 99;
    for (int b = -1; b <= 1; ++b) for (int a = -1; a <= 1; ++a) {
        const int i = static_cast<int>(fx) + a, j = static_cast<int>(fy) + b; const double cx = i + .5 + .7 * (scatter(i, j, 50) - .5), cy = j + .5 + .7 * (scatter(i, j, 51) - .5), d = std::hypot(x - cx, y - cy);
        if (d < best) { next = best; best = d; o.i = i; o.j = j; o.x = cx * wide; o.y = cy * wide; } else next = std::min(next, d);
    }
    o.edge = (next - best) * wide / 2; return o;
}
// On a wall in one piece the same picture stood again and again, in rows (seen in the game, 2026-12-31). So layout 1 lies in patches there too, each pushed to another place and turned, every second one the other way round, and layout 2 shows where they meet
constexpr double kUp = 1.25, kCovers = .06; constexpr float kCoversAll = .03f; // kUp: metres on a wall for a metre of height; kCovers: how badly layout 2 may suit a wall that has patches; kCoversAll: and the triangles round each of its points, in the middle
inline void on_wall_patch(const Patch& in, int kind, double way, double X, double Y, double z, double small, float* to)
{
    const double turn = kLaid[kind].turn * (2 * scatter(in.i, in.j, 57) - 1), c = std::cos(turn), s = std::sin(turn), a = way - in.x, b = z - in.y / kUp;
    on_wall(1, kind, in.x + a * c - b * s + 40 * scatter(in.i, in.j, 59), X, Y, in.y / kUp + a * s + b * c + 40 * scatter(in.i, in.j, 58), small, to); if ((in.i + in.j) & 1) to[0] = -to[0];
}
// a place on the rock's pictures, seen from above. in: the patch it belongs to (layout 1 only), else the layout goes on in one piece
inline void on_top(int which, double X, double Y, double small, const Patch* in, float* to)
{
    const auto k = static_cast<uint32_t>(which); double x = X + 1.6 * (2 * noise(X / 10, Y / 10, 42 + k) - 1), y = Y + 1.6 * (2 * noise(X / 9, Y / 9, 46 + k) - 1), turn = which == 1 ? kTopTurn1 : kTopTurn2;
    if (in) { turn = 5.2 * noise(in->x / 170, in->y / 170, 55) + kPatchTurn * (2 * scatter(in->i, in->j, 52) - 1); x -= in->x - 40 * scatter(in->i, in->j, 53); y -= in->y - 40 * scatter(in->i, in->j, 54); }
    else x += 6.5 * (2 * noise(X / 43, Y / 43, 40 + k) - 1), y += 6.5 * (2 * noise(X / 39, Y / 39, 44 + k) - 1);
    const double c = std::cos(turn), s = std::sin(turn), one = small / (which == 1 ? kTop1 * kTimes1 : kTop2); to[0] = static_cast<float>((x * c + y * s) * one * (in && (in->i + in->j) & 1 ? -1 : 1)); to[1] = static_cast<float>((x * s - y * c) * one);
}
// How the metres along the walls are counted where one layout has to do alone for walls that run in every direction: along that diagonal of the map which a face runs along more (asked over a few points, not for each alone), forwards or backwards,
// and from such a start that the picture goes on where two such areas meet: it is folded there, not torn. which: the diagonal it begins with. mine: the triangles, used: the points they have. across: this point counts along the other diagonal
constexpr double kTear = 8;                       // a triangle over which layout 1 runs so many times as far as the land does shows nothing of the rock any more: smooth gray
constexpr int kPast = 9;                         // so many points at most layout 2 goes on past such a triangle, before it changes its own way
// Every wall has an owner: the layout whose diagonal it runs along more. Layout 1 runs along its owner's diagonal too, on all of the wall, also beside the grounds and where layout 2 changes its way: there it has to show the rock alone.
// (Until 2027-01-01 it did that only well inside of a wall. Beside such a line it was pulled up to 50 times as long as wide and looked like wood: a patch for every 75 metres of a steep mountain.) Only where two owners meet does it change its way, and layout 2 covers that.
// Layout 2 runs along layout 1's diagonal only inside of walls that suit that one alone
constexpr double kCliff = 2.75; constexpr float kCliffs = .25f; // land that is not saved yet (fill_alone): a hill is laid as a cliff when at least so much of it (kCliffs) is steeper than kCliff (70 degrees); any other one from above
constexpr float kOwn = .5f, kOwnFar = .2f; constexpr int kOwnClose = 12; // a wall is layout 2's when it runs along layout 1's diagonal less than so (squared; 1: just along it, .5: between the two). kOwnFar: the same where no ground and no rock that lies is within kOwnClose points. There layout 2 shows every wall, so the line where two owners meet may lie deeper in its own walls, where its picture is not pulled: on a ridge it was
constexpr float kAlong = .8f, kAcross = .6f, kFits = .01f; // how much a wall that suits layout 1 alone runs along its diagonal at least, and along the other one at most (1: just along it, .71: between the two); kFits: how badly layout 1 may suit it
constexpr double kEvenly = .42, kCover = .2;      // kEvenly: as kOwn, for a whole piece where layout 1 is alone (ways()); kCover: layout 2 covers the line where two owners meet only where the wall pulls it less than this
struct Ways { std::vector<uint8_t> across; std::vector<double> way; };
inline void ways(const Ground& g, const std::vector<int>& mine, const std::vector<uint8_t>& used, int which, Ways& w)
{
    struct Meet { int p, q; double n, u, v, uv; }; struct How { double sign, from; }; // two areas side by side: over the edges between them, what both would count there. How: forwards (1) or backwards (-1), and from where; 0: not known yet
    static thread_local std::vector<std::array<float, 2>> runs_, sum_; static thread_local std::vector<int> area_, count_, roots_; static thread_local std::vector<uint8_t> beside_; static thread_local std::vector<Meet> meets_; static thread_local std::vector<How> how_; std::vector<int>& roots = roots_; std::vector<Meet>& meets = meets_;
    const size_t n = static_cast<size_t>(g.n); w.across.assign(n, 0); w.way.assign(n, 0); runs_.assign(n, {}); sum_.assign(n, {}); area_.assign(n, -1); count_.assign(n, 0); beside_.assign(n, 0); how_.assign(n, {0, 0});
    // plain pointers: the compiler would fetch each list's address anew after every write, and that took more time than the work itself
    std::array<float, 2>*runs = runs_.data(), *sum = sum_.data(); int *const area = area_.data(), *const count = count_.data(); uint8_t *const beside = beside_.data(), *const across = w.across.data(); How* const how = how_.data(); const uint8_t* const on = used.data(); const uint16_t* const corners = g.corners; const float *const xyz = g.xyz, *const rises = g.rises; const int *const first_ = mine.data(), *const last_ = first_ + mine.size();
    for (size_t k = 0; k < n; ++k) if (on[k]) { const float x = rises[2 * k], y = rises[2 * k + 1], o = which == 1 ? x + y : x - y; runs[k] = {x * x + y * y, o * o / 2}; }
    for (int again = 0; again < 2; ++again) { std::fill(sum, sum + n, std::array<float, 2>{}); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; for (size_t i = 0; i < 2; ++i) { const float v = runs[c[0]][i] + runs[c[1]][i] + runs[c[2]][i]; for (int e = 0; e < 3; ++e) sum[c[e]][i] += v; } } std::swap(runs, sum); }
    for (size_t k = 0; k < n; ++k) across[k] = on[k] && runs[k][1] < static_cast<float>(kEvenly) * runs[k][0];
    const auto root = [area](int k) { for (;;) { const int up = area[k]; if (up == k) return k; k = area[k] = area[up]; } };
    const auto edges = [&](const auto& f) { for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; f(c[0], c[1]); f(c[1], c[2]); f(c[2], c[0]); } };
    const auto areas = [&] { // points side by side that count along the same diagonal. area: the area's first point
        std::fill(area, area + n, -1); std::fill(count, count + n, 0); for (size_t k = 0; k < n; ++k) if (on[k]) area[k] = static_cast<int>(k);
        edges([&](size_t p, size_t q) { if (across[p] == across[q]) { const int r = root(static_cast<int>(p)), s = root(static_cast<int>(q)); if (r != s) area[std::max(r, s)] = std::min(r, s); } });
        for (size_t k = 0; k < n; ++k) if (on[k]) { area[k] = root(static_cast<int>(k)); ++count[area[k]]; }
    };
    areas(); edges([&](size_t p, size_t q) { if (area[p] != area[q]) beside[static_cast<size_t>(area[p])] = beside[static_cast<size_t>(area[q])] = 1; });
    bool some = false; for (size_t k = 0; k < n; ++k) if (on[k] && beside[area[k]] && count[area[k]] < kTinyArea) across[k] ^= 1, some = true; if (some) areas();
    const auto along = [&](size_t a, double x, double y) { return diagonal(across[a] ? 3 - which : which, x, y); };
    meets.clear(); size_t found = 0; edges([&](size_t p, size_t q) { // found: most edges between two areas follow each other
        if (area[p] == area[q]) return; if (area[p] > area[q]) std::swap(p, q); size_t i = found < meets.size() && meets[found].p == area[p] && meets[found].q == area[q] ? found : 0; while (i < meets.size() && (meets[i].p != area[p] || meets[i].q != area[q])) ++i; if (i == meets.size()) meets.push_back({area[p], area[q], 0, 0, 0, 0}); found = i;
        const double x = (xyz[3 * p] + xyz[3 * q]) / 2., y = (xyz[3 * p + 1] + xyz[3 * q + 1]) / 2., u = along(p, x, y), v = along(q, x, y); Meet& m = meets[i]; ++m.n; m.u += u; m.v += v; m.uv += u * v; });
    // the largest area begins as every piece of the map counts, the others follow it over the longest edges between them
    roots.clear(); for (size_t k = 0; k < n; ++k) if (on[k] && area[k] == static_cast<int>(k)) roots.push_back(static_cast<int>(k));
    std::stable_sort(roots.begin(), roots.end(), [&](int a, int b) { const size_t p = static_cast<size_t>(a), q = static_cast<size_t>(b); return across[p] != across[q] ? across[p] < across[q] : count[p] > count[q]; });
    for (size_t at = 0; at <= roots.size(); ++at) {
        if (at) { const size_t first = static_cast<size_t>(roots[at - 1]); if (how[first].sign != 0) continue; how[first] = {1, along(first, g.x, g.y)}; }
        for (;;) {
            const Meet* m = nullptr; for (const Meet& o : meets) if ((how[static_cast<size_t>(o.p)].sign == 0) != (how[static_cast<size_t>(o.q)].sign == 0) && (!m || o.n > m->n)) m = &o; if (!m) break;
            const bool known = how[static_cast<size_t>(m->p)].sign != 0; const How h = how[static_cast<size_t>(known ? m->p : m->q)]; const double sign = m->uv * m->n < m->u * m->v ? -h.sign : h.sign, there = known ? m->u : m->v, here = known ? m->v : m->u;
            how[static_cast<size_t>(known ? m->q : m->p)] = {sign, h.from + std::round((h.sign * there - sign * here) / m->n)}; // whole metres: else the picture would creep over a face while land beside it is raised
        }
    }
    { double* const way = w.way.data(); for (size_t k = 0; k < n; ++k) if (on[k]) { const How h = how[area[k]]; way[k] = h.sign * along(k, xyz[3 * k], xyz[3 * k + 1]) + h.from; } }
}
// which points of a rock lie (asked over a few points, not for each alone). mine: its triangles, used: the points they have. Close to the grounds rock lies up to kLyingClose: where the line between rock that lies and a wall runs into grass,
// both layouts change their ways at once, and two or three triangles show neither. So fewer of these lines end there
inline void lying(const Ground& g, const std::vector<int>& mine, const std::vector<uint8_t>& used, std::vector<uint8_t>& out)
{
    static thread_local std::vector<float> up_, much_, sum_, steep_; static thread_local std::vector<int> area_, many_, touch_; static thread_local std::vector<uint8_t> beside_; const size_t n = static_cast<size_t>(g.n); up_.assign(n, 0); much_.assign(n, 0); sum_.resize(2 * n); out.assign(n, 0);
    float *const up = up_.data(), *const much = much_.data(), *const sum = sum_.data(); uint8_t* const lies = out.data(); const uint8_t* const on = used.data(); const uint16_t* const corners = g.corners; const int *const first_ = mine.data(), *const last_ = first_ + mine.size();
    for (size_t k = 0; k < n; ++k) if (on[k]) { much[k] = static_cast<float>(g.rock[k].much); up[k] = static_cast<float>(std::hypot(static_cast<double>(g.rises[2 * k]), static_cast<double>(g.rises[2 * k + 1])) / (2. * reach(g.step))) * much[k]; } // only rock that is seen has a say: where a wall ends in grass its edge stays a wall
    for (int again = 0; again < (g.step < 2 ? 4 : 2); ++again) {
        std::fill(sum, sum + 2 * n, 0.f); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; const float v = up[c[0]] + up[c[1]] + up[c[2]], w = much[c[0]] + much[c[1]] + much[c[2]]; for (int e = 0; e < 3; ++e) sum[2 * static_cast<size_t>(c[e])] += v, sum[2 * static_cast<size_t>(c[e]) + 1] += w; }
        for (size_t k = 0; k < n; ++k) if (on[k]) up[k] = sum[2 * k] / 16, much[k] = sum[2 * k + 1] / 16;
    }
    static thread_local std::vector<uint8_t> close_, wider_; close_.assign(n, 0); for (size_t k = 0; k < n; ++k) close_[k] = on[k] && g.rock[k].much < 250; for (int again = 0; again < kClose; ++again) { wider_ = close_; for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (close_[c[0]] | close_[c[1]] | close_[c[2]]) wider_[c[0]] = wider_[c[1]] = wider_[c[2]] = 1; } close_.swap(wider_); } const uint8_t* const close = close_.data();
    bool some = false; for (size_t k = 0; k < n; ++k) { up[k] = much[k] > 0 ? up[k] / much[k] : 9.f; lies[k] = on[k] && up[k] < static_cast<float>(close[k] ? kLyingClose : kLying); some = some || lies[k]; } if (!some) return;
    area_.assign(n, 0); many_.assign(n, 0); touch_.assign(n, 0); steep_.assign(n, 0); beside_.assign(n, 0); int *const area = area_.data(), *const many = many_.data(), *const touch = touch_.data(); float* const steep = steep_.data(); uint8_t* const beside = beside_.data();
    const auto root = [area](int k) { for (;;) { const int a = area[k]; if (a == k) return k; k = area[k] = area[a]; } };
    const auto edges = [&](const auto& f) { for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; f(c[0], c[1]); f(c[1], c[2]); f(c[2], c[0]); } };
    for (size_t k = 0; k < n; ++k) area[k] = static_cast<int>(k);
    edges([&](size_t p, size_t q) { if (lies[p] == lies[q]) { const int r = root(static_cast<int>(p)), s = root(static_cast<int>(q)); if (r != s) area[std::max(r, s)] = std::min(r, s); } });
    for (size_t k = 0; k < n; ++k) if (on[k]) { const size_t r = static_cast<size_t>(root(static_cast<int>(k))); ++many[r]; steep[r] += up[k]; }
    edges([&](size_t p, size_t q) { if (lies[p] == lies[q]) return; if (lies[q]) std::swap(p, q); const size_t r = static_cast<size_t>(root(static_cast<int>(p))); beside[r] = beside[static_cast<size_t>(root(static_cast<int>(q)))] = 1; if (much[q] > 0) ++touch[r]; }); // p lies. touch: 4 for each step of the line where it meets a wall
    const int tiny = std::max(6, kTinyLying / (g.step * g.step)), small = std::max(6, kSmallWall / (g.step * g.step)); for (size_t k = 0; k < n; ++k) if (on[k]) { const size_t r = static_cast<size_t>(root(static_cast<int>(k))); if (beside[r] && (lies[k] ? many[r] < tiny || 4 * many[r] * g.step < kLedge * touch[r] : many[r] < small && steep[r] < kStillLies * static_cast<float>(many[r]))) lies[k] ^= 1; } // a small spot goes with what is round it
}
// whose wall each point stands on (1: layout 2's). Asked over a few points round it: else the line between two owners would jump from point to point. mine: the rock's triangles, used: the points they have, flat: those that lie
inline void owners(const Ground& g, const std::vector<int>& mine, const std::vector<uint8_t>& used, const std::vector<uint8_t>& flat, std::vector<uint8_t>& out)
{
    static thread_local std::vector<std::array<float, 2>> runs_, sum_; const size_t n = static_cast<size_t>(g.n); runs_.assign(n, {}); sum_.resize(n); out.assign(n, 0); std::array<float, 2>*runs = runs_.data(), *sum = sum_.data(); const uint16_t* const corners = g.corners; const int *const first_ = mine.data(), *const last_ = first_ + mine.size();
    for (size_t k = 0; k < n; ++k) if (used[k] && !flat[k]) { const float x = g.rises[2 * k], y = g.rises[2 * k + 1]; runs[k] = {x * x + y * y, (x + y) * (x + y) / 2}; }
    for (int again = 0; again < 3; ++again) { std::fill(sum, sum + n, std::array<float, 2>{}); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; for (size_t i = 0; i < 2; ++i) { const float v = runs[c[0]][i] + runs[c[1]][i] + runs[c[2]][i]; for (int e = 0; e < 3; ++e) sum[c[e]][i] += v; } } std::swap(runs, sum); }
    static thread_local std::vector<uint8_t> close_, wider_; close_.assign(n, 0); for (size_t k = 0; k < n; ++k) close_[k] = used[k] && (flat[k] || g.rock[k].much < 255 - kTrace);
    for (int again = 0; again < kOwnClose; ++again) { wider_ = close_; const uint8_t* const is = close_.data(); uint8_t* const to = wider_.data(); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (is[c[0]] | is[c[1]] | is[c[2]]) to[c[0]] = to[c[1]] = to[c[2]] = 1; } close_.swap(wider_); }
    for (size_t k = 0; k < n; ++k) out[k] = used[k] && !flat[k] && runs[k][1] < (close_[k] ? kOwn : kOwnFar) * runs[k][0];
}
// A piece with some of its neighbours' land round it. What lies and what is a wall, and where a layout changes its way, is decided by what is round a point: pieces that knew only themselves decided otherwise at their edges than the pieces beside them,
// and the rock's picture jumped there, every 128 metres (at 26 of 100 places where rock runs over such an edge, now at 3; seen 2027-01-01). The piece's own points and triangles come first in every list, so whoever asks takes the first ones
constexpr int kRound = 16, kRoundMost = 64, kAsked = 9; // so many points to each side, and no more metres than the builder has round a block (live_build.py, EDGE). kAsked: so far beside the piece a layout still has a say (kPast, and the rings round that)
constexpr int steps_round(int step) { return std::max(1, std::min(kRound, (kRoundMost - std::max(2, step)) / step)); }
struct Margin {
    std::vector<float> xyz, rises, near_, wide; std::vector<Shown> shown; std::vector<uint32_t> light, mix; std::vector<uint16_t> corners; Ground g{};
    // up(X, Y): how high the land is at this place of the world; at(X, Y, rises): how much rock is there and which, and how the land rises
    template <class Up, class At> const Ground& round(const Ground& o, int steps, const Up& up, const At& at)
    {
        const size_t n = static_cast<size_t>(o.n), t = static_cast<size_t>(o.triangles); const float one = static_cast<float>(o.step); if (steps < 1 || n < 9) return o;
        int side = 1; while (static_cast<size_t>(side) < n && o.xyz[3 * side + 1] == o.xyz[1]) ++side; --side; const size_t grid = (static_cast<size_t>(side) + 1) * (static_cast<size_t>(side) + 1); // row by row from the south-west, then the hem that hangs down round it: so every piece of a map is made
        const float west = o.xyz[0], south = o.xyz[1], long_ = static_cast<float>(side) * one; const auto is = [&](size_t k, float x, float y) { return std::fabs(o.xyz[3 * k] - x) < .1f && std::fabs(o.xyz[3 * k + 1] - y) < .1f; };
        const int all = side + 1 + 2 * steps; const size_t more = static_cast<size_t>(all) * static_cast<size_t>(all) - grid, whole = n + more; if (side < 2 || n < grid || whole > 65000 || !is(static_cast<size_t>(side), west + long_, south) || !is(grid - 1, west + long_, south + long_) || !is(grid - 1 - static_cast<size_t>(side), west, south + long_)) return o;
        const auto own = [&](int i, int j) { return static_cast<size_t>(j) * static_cast<size_t>(side + 1) + static_cast<size_t>(i); }; bool edge = false; for (int i = 0; i <= side && !edge; ++i) edge = o.rock[own(i, 0)].much || o.rock[own(i, side)].much || o.rock[own(0, i)].much || o.rock[own(side, i)].much; if (!edge) return o; // no rock runs over an edge
        const auto put = [whole](auto& to, const auto* from, size_t many, size_t each) { to.resize(whole * each); std::copy(from, from + many * each, to.begin()); };
        put(xyz, o.xyz, n, 3); put(rises, o.rises, n, 2); put(near_, o.l.near_, n, 2); put(wide, o.l.wide, n, 2); put(shown, o.rock, n, 1); put(light, o.l.light, n, 1); put(mix, o.l.mix, n, 1); corners.resize(3 * t + 6 * static_cast<size_t>(all - 1) * static_cast<size_t>(all - 1)); std::copy(o.corners, o.corners + 3 * t, corners.begin());
        const size_t below = static_cast<size_t>(steps) * static_cast<size_t>(all), beside = 2 * static_cast<size_t>(steps); const auto place = [&](int i, int j) { const size_t a = static_cast<size_t>(i + steps); return j < 0 ? n + static_cast<size_t>(j + steps) * static_cast<size_t>(all) + a : j > side ? n + below + static_cast<size_t>(side + 1) * beside + static_cast<size_t>(j - side - 1) * static_cast<size_t>(all) + a : i < 0 ? n + below + static_cast<size_t>(j) * beside + a : i > side ? n + below + static_cast<size_t>(j) * beside + static_cast<size_t>(steps + i - side - 1) : own(i, j); };
        const int east0 = static_cast<int>(std::lround(o.x + west)), north0 = static_cast<int>(std::lround(o.y + south)); for (int j = -steps; j <= side + steps; ++j) for (int i = -steps; i <= side + steps; ++i) { if (j >= 0 && j <= side && i == 0) i = side + 1; const size_t k = place(i, j); const int e_ = east0 + i * o.step, n_ = north0 + j * o.step; shown[k] = at(e_, n_, &rises[2 * k]); xyz[3 * k] = west + static_cast<float>(i) * one; xyz[3 * k + 1] = south + static_cast<float>(j) * one; xyz[3 * k + 2] = static_cast<float>(up(e_, n_)); near_[2 * k] = near_[2 * k + 1] = wide[2 * k] = wide[2 * k + 1] = 0; light[k] = ~0u; mix[k] = 255; }
        uint16_t* to = corners.data() + 3 * t; for (int j = -steps; j < side + steps; ++j) for (int i = -steps; i < side + steps; ++i) {
            if (j >= 0 && j < side && i == 0) { i = side - 1; continue; } const size_t c[4] = {place(i, j), place(i + 1, j), place(i + 1, j + 1), place(i, j + 1)}; if (!(shown[c[0]].much | shown[c[1]].much | shown[c[2]].much | shown[c[3]].much)) continue; // no rock: nothing to decide
            const bool first = std::fabs(xyz[3 * c[0] + 2] - xyz[3 * c[2] + 2]) <= std::fabs(xyz[3 * c[1] + 2] - xyz[3 * c[3] + 2]); for (const size_t e : first ? std::array<size_t, 6>{0, 1, 2, 0, 2, 3} : std::array<size_t, 6>{0, 1, 3, 1, 2, 3}) *to++ = static_cast<uint16_t>(c[e]); // cut in two as ground_grid does it
        }
        g = o; g.n = static_cast<int>(whole); g.own = o.n; g.near_by = long_ / 2 + (static_cast<float>(kAsked) + .5f) * one; g.xyz = xyz.data(); g.l = {light.data(), mix.data(), near_.data(), wide.data()}; g.rock = shown.data(); g.rises = rises.data(); g.triangles = static_cast<int>((to - corners.data()) / 3); g.corners = corners.data(); return g;
    }
};
// A picture repeats: shifted by whole pictures, a part of a layout looks as before. So where a torn triangle has to show after all (a line of layout 1 runs into one of layout 2 there, neither is whole), the areas round it are shifted until they
// are less than a picture apart at that place. Before, each counted its metres from the middle of the map, hundreds of pictures lay between the corners of such a triangle, and it was one smear. uv: the layout, its numbers `times` as often in pictures;
// n: so many points are seen, share: how much of the rock reads it there (at `place`), holds: points that other grounds read in this layout too (flags with `bit`): they stay
inline void whole_pictures(const uint16_t* corners, const std::vector<int>& mine, size_t n, const float* xyz, float* uv, float times, const std::array<int, 4>* share, size_t place, const uint8_t* flags, uint8_t bit)
{
    struct Meet { size_t p, q; double n, u, v; }; // two areas: how far apart they are where a torn triangle shows, each place as much as it shows
    static thread_local std::vector<int> torn_, area_; static thread_local std::vector<std::array<int, 2>> by_; static thread_local std::vector<uint8_t> holds_; static thread_local std::vector<Meet> meets_; torn_.clear(); meets_.clear();
    const auto apart = [&](size_t p, size_t q) { const float u = (uv[2 * p] - uv[2 * q]) * times, v = (uv[2 * p + 1] - uv[2 * q + 1]) * times, x = xyz[3 * p] - xyz[3 * q], y = xyz[3 * p + 1] - xyz[3 * q + 1], z = xyz[3 * p + 2] - xyz[3 * q + 2]; return u * u + v * v > .25f * (x * x + y * y + z * z); }; // more than half a picture for a metre: no layout runs so far by itself
    for (const int t : mine) { const uint16_t* const c = corners + 3 * t; if (c[0] < n && c[1] < n && c[2] < n && share[c[0]][place] + share[c[1]][place] + share[c[2]][place] && (apart(c[0], c[1]) || apart(c[1], c[2]) || apart(c[2], c[0]))) torn_.push_back(t); }
    if (torn_.empty()) return;
    area_.resize(n); int* const area = area_.data(); for (size_t k = 0; k < n; ++k) area[k] = static_cast<int>(k); // the areas that are whole: points side by side
    const auto top = [area](size_t k) { for (;;) { const size_t up = static_cast<size_t>(area[k]); if (up == k) return k; area[k] = area[up]; k = up; } };
    const auto whole = [&](size_t p, size_t q) { if (area[p] == area[q]) return true; const size_t r = top(p), o = top(q); if (r == o) return true; if (apart(p, q)) return false; area[std::max(r, o)] = static_cast<int>(std::min(r, o)); return true; };
    for (const int t : mine) { const uint16_t* const c = corners + 3 * t; if (c[0] < n && c[1] < n && c[2] < n && !(whole(c[0], c[1]) & whole(c[1], c[2]))) whole(c[2], c[0]); }
    by_.assign(n, {0, 0}); holds_.assign(n, 0); for (size_t k = 0; k < n; ++k) { area[k] = static_cast<int>(top(k)); if (flags[k] & bit) holds_[static_cast<size_t>(area[k])] = 1; }
    for (const int t : torn_) { const uint16_t* const c = corners + 3 * t; const double w = share[c[0]][place] + share[c[1]][place] + share[c[2]][place]; for (int e = 0; e < 3; ++e) {
        size_t p = c[e], q = c[e == 2 ? 0 : e + 1]; if (area[p] == area[q]) continue; if (area[p] > area[q]) std::swap(p, q); const size_t r = static_cast<size_t>(area[p]), o = static_cast<size_t>(area[q]); size_t i = 0; while (i < meets_.size() && (meets_[i].p != r || meets_[i].q != o)) ++i; if (i == meets_.size()) meets_.push_back({r, o, 0, 0, 0});
        Meet& m = meets_[i]; m.n += w; m.u += w * (uv[2 * p] - uv[2 * q]) * times; m.v += w * (uv[2 * p + 1] - uv[2 * q + 1]) * times; } }
    std::stable_sort(meets_.begin(), meets_.end(), [](const Meet& m, const Meet& o) { return m.n > o.n; });
    // the areas join one after the other, where most of it shows first. by: an area moves by so many pictures, and by those of the one it joined. Only the areas' own numbers change from here on: up[a] is the one that a joined
    static thread_local std::vector<int> up_; up_.resize(n); for (size_t k = 0; k < n; ++k) up_[k] = static_cast<int>(k); std::array<int, 2> a{}, b{};
    const auto root = [&](size_t k, std::array<int, 2>& by) { by = {0, 0}; while (up_[k] != static_cast<int>(k)) by[0] += by_[k][0], by[1] += by_[k][1], k = static_cast<size_t>(up_[k]); return k; };
    for (const Meet& m : meets_) { size_t r = root(m.p, a), o = root(m.q, b); if (r == o || (holds_[r] && holds_[o])) continue; std::array<int, 2> by{static_cast<int>(std::lround(m.u / m.n)) + a[0] - b[0], static_cast<int>(std::lround(m.v / m.n)) + a[1] - b[1]}; if (holds_[o]) std::swap(r, o), by = {-by[0], -by[1]}; up_[o] = static_cast<int>(r); by_[o] = by; }
    for (size_t k = 0; k < n; ++k) if (flags[k]) { root(static_cast<size_t>(area[k]), a); for (size_t i = 0; i < 2; ++i) if (a[i]) uv[2 * k + i] = static_cast<float>(uv[2 * k + i] + static_cast<double>(a[i]) / times); }
}
// How long the picture of a layout is pulled on a triangle: 1 = as the layout has it on flat land, metres for one picture. uv: the layout's list, shown `times` as often. 0: the layout is torn there
constexpr double kPulled = 1.7, kPulledMost = 9, kPulledTells = 2; // a layout that is pulled more than kPulled times shows less of a wall wherever the other one does better
inline double pulled(const float* xyz, const uint16_t* c, const float* uv, double times, double metres)
{
    double e[2][3], d[2][2]; for (int q = 0; q < 2; ++q) { for (int i = 0; i < 3; ++i) e[q][i] = xyz[3 * c[q + 1] + i] - xyz[3 * c[0] + i]; for (int i = 0; i < 2; ++i) d[q][i] = (uv[2 * c[q + 1] + i] - uv[2 * c[0] + i]) * times; }
    const double a = e[0][0] * e[0][0] + e[0][1] * e[0][1] + e[0][2] * e[0][2], b = e[1][0] * e[1][0] + e[1][1] * e[1][1] + e[1][2] * e[1][2], m = e[0][0] * e[1][0] + e[0][1] * e[1][1] + e[0][2] * e[1][2], all = a * b - m * m; if (!(all > 1e-6)) return 0;
    const double u = d[0][0] * d[0][0] + d[0][1] * d[0][1], v = d[1][0] * d[1][0] + d[1][1] * d[1][1], w = d[0][0] * d[1][0] + d[0][1] * d[1][1]; if (u > .25 * a || v > .25 * b) return 0; // half a picture a metre: no layout runs so far where it is whole
    const double sum = (u * b - 2 * w * m + v * a) / all, turn = d[0][0] * d[1][1] - d[0][1] * d[1][0], least = (sum - std::sqrt(std::max(0., sum * sum - 4 * turn * turn / all))) / 2; return std::min(kPulledMost, 1 / (metres * std::sqrt(std::max(least, 1e-9)))); // least: the picture's smallest run over a metre, squared
}
constexpr double kTall = 2.75; // past a jump layout 2 goes on from above only over walls up to so steep (metres up for a metre across, 70 degrees): on steeper ones that way is pulled three times and more
// Along a line where two owners meet the grounds' way goes on down the wall (kPast). The slope pulls it long there: on a steep hill a band of stripes ran down its middle (seen in the game, 2027-01-01). So its picture is drawn together sideways
// by as much as the slope pulls it, then it is larger there, but even. since: in which round a point came to that way (0: it always had it, or has it not). own: so many points are the piece's. from: the grounds' layout, often: how often it shows.
// by: how far each point's place on the picture moves, in pictures
constexpr int kGently = 3; // so many rounds until all of it is drawn together: beside the first ones lies rock that is not. And so many points from the piece's edge: how the grounds' way runs beyond it only the next piece knows, and the two must agree there
inline void draw_together(const Ground& g, const std::vector<int>& mine, const std::vector<int>& cuts, const std::vector<uint8_t>& since, size_t own, const float* from, float often, std::vector<std::array<float, 2>>& by)
{
    by.assign(own, {}); if (cuts.empty() || std::none_of(since.begin(), since.begin() + static_cast<std::ptrdiff_t>(own), [](uint8_t v) { return v != 0; })) return;
    static thread_local std::vector<std::array<float, 3>> middle_, next_; static thread_local std::vector<std::array<float, 5>> runs_; const size_t n = static_cast<size_t>(g.n); const uint16_t* const corners = g.corners; const float* const xyz = g.xyz;
    // where the line runs: its own points know it by their triangles, the others by those. And it is evened out: where it bends, two points side by side would look for it at different places
    middle_.assign(n, {}); next_.resize(n); std::array<float, 3>* middle = middle_.data(), *next = next_.data(); const auto known = [&] { for (size_t k = 0; k < n; ++k) if (middle[k][2] > 0) middle[k] = {middle[k][0] / middle[k][2], middle[k][1] / middle[k][2], 1}; };
    for (const int t : cuts) { const uint16_t* const c = corners + 3 * t; for (size_t i = 0; i < 2; ++i) { const float at = (xyz[3 * c[0] + i] + xyz[3 * c[1] + i] + xyz[3 * c[2] + i]) / 3; for (int e = 0; e < 3; ++e) middle[c[e]][i] += at; } for (int e = 0; e < 3; ++e) middle[c[e]][2] += 1; }
    known(); for (int again = 0; again < 4; ++again) { // over two points to each side, no further
        std::fill(next, next + n, std::array<float, 3>{}); for (const int t : mine) { const uint16_t* const c = corners + 3 * t; const auto &p = middle[c[0]], &q = middle[c[1]], &r = middle[c[2]]; const float many = p[2] + q[2] + r[2]; if (!(many > 0)) continue; for (int e = 0; e < 3; ++e) if ((again < 2 && since[c[e]]) || middle[c[e]][2] > 0) { auto& to = next[c[e]]; to[0] += p[0] + q[0] + r[0], to[1] += p[1] + q[1] + r[1], to[2] += many; } }
        std::swap(middle, next); known();
    }
    runs_.assign(own, {}); for (const int t : mine) { // how far the grounds' way runs for a metre to the east (two numbers) and to the north, and by how many triangles that is known
        const uint16_t* const c = corners + 3 * t; if (c[0] >= own || c[1] >= own || c[2] >= own || !(since[c[0]] | since[c[1]] | since[c[2]])) continue; const float *const o = xyz + 3 * c[0], *const a = xyz + 3 * c[1], *const b = xyz + 3 * c[2], ax = a[0] - o[0], ay = a[1] - o[1], bx = b[0] - o[0], by_ = b[1] - o[1], d = ax * by_ - bx * ay; if (std::fabs(d) < .5f) continue; // the hem hangs straight down
        for (size_t v = 0; v < 2; ++v) { const float u = (from[2 * c[1] + v] - from[2 * c[0] + v]) * often, w = (from[2 * c[2] + v] - from[2 * c[0] + v]) * often; for (int e = 0; e < 3; ++e) runs_[c[e]][v] += (u * by_ - w * ay) / d, runs_[c[e]][2 + v] += (w * ax - u * bx) / d; } for (int e = 0; e < 3; ++e) runs_[c[e]][4] += 1;
    }
    const float one = static_cast<float>(g.step), edge = g.own ? g.near_by - (static_cast<float>(kAsked) + .5f) * one : 1e9f;
    for (size_t k = 0; k < own; ++k) if (since[k] && middle[k][2] > 0 && runs_[k][4] > 0) { // owners meet where a wall faces along one of the map's axes: sideways is the other one
        const float x = g.rises[2 * k], y = g.rises[2 * k + 1], up = std::hypot(x, y) / (2 * static_cast<float>(reach(g.step))), less = (1 - 1 / std::sqrt(1 + up * up)) * std::clamp(std::min(static_cast<float>(since[k]), (edge - std::max(std::fabs(xyz[3 * k]), std::fabs(xyz[3 * k + 1]))) / one) / static_cast<float>(kGently), 0.f, 1.f); const size_t north = std::fabs(x) > std::fabs(y) ? 1 : 0;
        const float beside = xyz[3 * k + north] - middle[k][north]; for (size_t v = 0; v < 2; ++v) by[k][v] = -less * beside * runs_[k][2 * north + v] / runs_[k][4];
    }
}
// fills one rock part: its lists for every point. of: from sort_out. layout: which layout each of the four grounds reads (1 or 2). lit: the light of a point counts for the grounds too (the soft greens); else it is the rock's alone. small: how much of the pictures' repeats this size of piece shows (1; the pieces for afar less)
inline void fill(const Ground& g, const uint8_t* of, const int (&layout)[4], bool lit, double small, Part& p)
{
    const size_t n = static_cast<size_t>(g.n), mine_ = g.own ? static_cast<size_t>(g.own) : n; p.light.assign(g.l.light, g.l.light + n); p.mix.assign(g.l.mix, g.l.mix + n); p.near_.assign(g.l.near_, g.l.near_ + 2 * n); p.wide.assign(g.l.wide, g.l.wide + 2 * n);
    static thread_local std::vector<uint8_t> flags_, more_; static thread_local std::vector<int> mine, cuts; static thread_local std::vector<double> way_; static thread_local std::vector<std::array<int, 4>> share_; static thread_local std::vector<uint8_t> flat_, above_, stands_, across_, low_, wide_; static thread_local std::vector<std::array<float, 3>> suits_; static thread_local std::vector<int> walls; static thread_local std::vector<Patch> patch_;
    enum : uint8_t { Used = 1, Need = 2, Top = 4, Torn1 = 8, Torn2 = 16, Near = 32 };
    flags_.assign(n, 0); more_.assign(n, 0); mine.clear(); share_.assign(n, {}); { uint8_t* const f = flags_.data(); for (int t = 0; t < g.triangles; ++t) if (of[t] == p.kind + 1) { mine.push_back(t); for (int e = 0; e < 3; ++e) f[g.corners[3 * t + e]] = Used; } } if (mine.empty()) return;
    lying(g, mine, flags_, flat_); owners(g, mine, flags_, flat_, across_); for (std::vector<uint8_t>* v : {&above_, &stands_, &low_, &wide_}) v->assign(n, 0); way_.assign(n, 0); cuts.clear(); suits_.assign(n, {}); patch_.assign(n, {}); // from here on over plain pointers (see ways())
    uint8_t *const flags = flags_.data(), *const more = more_.data(), *const flat = flat_.data(), *const above = above_.data(), *const stands = stands_.data(), *const across = across_.data(), *const low = low_.data(), *const broad = wide_.data(); std::array<int, 4>* const share = share_.data(); std::array<float, 3>* const suits = suits_.data(); Patch* const patch = patch_.data(); const uint16_t* const corners = g.corners; const float *const xyz = g.xyz, *const rises = g.rises; const int *const first_ = mine.data(), *const last_ = first_ + mine.size();
    const auto weight = [&](size_t k, int (&v)[4]) { const uint32_t w = g.l.mix[k]; v[0] = w & 255; v[1] = w >> 8 & 255; v[2] = w >> 16 & 255; v[3] = std::max(0, 255 - v[0] - v[1] - v[2]); };
    if (!p.set) { // the two grounds there is most of beside the rock
        int64_t total[4]{}; for (size_t k = 0; k < mine_; ++k) if (flags[k]) { int v[4]; weight(k, v); for (int e = 0; e < 4; ++e) total[e] += static_cast<int64_t>(v[e]) * (255 - g.rock[k].much); }
        int o[4] = {0, 1, 2, 3}; std::stable_sort(o, o + 4, [&](int a, int b) { return total[a] > total[b]; }); p.keep[0] = std::min(o[0], o[1]); p.keep[1] = std::max(o[0], o[1]); p.rocks[0] = std::min(o[2], o[3]); p.rocks[1] = std::max(o[2], o[3]);
    }
    const int k0 = p.keep[0], k1 = p.keep[1], r1 = p.rocks[0], r2 = p.rocks[1]; const bool first = ground_layout(layout, p.keep) == 1;
    const auto grow = [&](uint8_t* v, int rings) { while (rings-- > 0) { std::memcpy(more, v, n); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (v[c[0]] | v[c[1]] | v[c[2]]) more[c[0]] = more[c[1]] = more[c[2]] = 1; } std::memcpy(v, more, n); } };
    for (size_t k = 0; k < n; ++k) if (flags[k]) { // what each point has: the two that stay share what the rock leaves, as they shared the whole; a ground that has no place here goes to the one of the two there is more of
        int v[4]; weight(k, v); const int much = g.rock[k].much, left = 255 - much; v[v[k0] >= v[k1] ? k0 : k1] += v[r1] + v[r2]; const int a = (v[k0] * left + 127) / 255; share[k][static_cast<size_t>(k0)] = a; share[k][static_cast<size_t>(k1)] = left - a; share[k][static_cast<size_t>(r1)] = much;
        if (left > kTrace) flags[k] |= Need;
    }
    // Inside a triangle a layout is read in one way only; where it changes its way (Torn1, Torn2) no rock reads it: the other one shows the rock there.
    // Layout 1, the rock's own: from above where rock lies (in patches; in one piece near a ground, Near), on a wall along its owner's diagonal (across: that is layout 2's).
    // Layout 2: as the grounds have it where one of them needs it (Top); else from above on rock that lies and two points further up the wall beside it, so the two never change at the same place; a wall layout on walls
    const auto ring = [&](uint8_t from, uint8_t to) { std::memcpy(more, flags, n); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if ((flags[c[0]] | flags[c[1]] | flags[c[2]]) & from) for (int e = 0; e < 3; ++e) more[c[e]] |= to; } std::memcpy(flags, more, n); };
    ring(Need, Top); ring(Top, Near); ring(Near, Near);
    // Where rock that lies ends at a wall steeper than some 63 degrees, layout 2 keeps the wall's way for two more points on the flat side: seen from above it would be pulled long down the wall. At gentler ones it goes on from above for two points up the wall
    const auto steep_ = [&](size_t k) { return flags[k] && !flat[k] && std::hypot(static_cast<double>(rises[2 * k]), static_cast<double>(rises[2 * k + 1])) > kSheer * 2. * reach(g.step); };
    for (size_t k = 0; k < n; ++k) low[k] = steep_(k); grow(low, 2); for (size_t k = 0; k < n; ++k) { low[k] = low[k] && flat[k]; above[k] = flat[k] && !low[k]; } grow(above, 2); for (size_t k = 0; k < n; ++k) if (low[k] || steep_(k)) above[k] = 0;
    { std::memcpy(broad, low, n); grow(broad, 1); for (size_t k = 0; k < n; ++k) if (broad[k] && flat[k]) flags[k] |= Near; } // layout 1 lies there in one piece
    const auto asked = [&](size_t k) { return k < mine_ || (std::fabs(xyz[3 * k]) < g.near_by && std::fabs(xyz[3 * k + 1]) < g.near_by); }; // the land round a piece: only what lies close enough to have a say
    const bool patches = g.step <= 4; for (size_t k = 0; k < n; ++k) if (flat[k] && patches && !(flags[k] & Near) && asked(k)) { patch[k] = patch_at(g.x + xyz[3 * k], g.y + xyz[3 * k + 1]); } else flags[k] |= flat[k] ? Near : 0;
    const auto same1 = [&](size_t p, size_t q) { return flat[p] == flat[q] && (!flat[p] || ((flags[p] & Near) == (flags[q] & Near) && patch[p].i == patch[q].i && patch[p].j == patch[q].j)); };
    const auto way2 = [&](size_t k) { return flags[k] & Top ? 2 : above[k] ? 1 : 0; };
    walls.clear(); for (const int t : mine) {
        const uint16_t* const c = corners + 3 * t; const bool one = same1(c[0], c[1]) && same1(c[1], c[2]), two = way2(c[0]) == way2(c[1]) && way2(c[1]) == way2(c[2]); if (one && !flat[c[0]]) { walls.push_back(t); for (int e = 0; e < 3; ++e) stands[c[e]] = 1; }
        for (int e = 0; e < 3; ++e) flags[c[e]] |= static_cast<uint8_t>((one ? 0 : Torn1) | (two ? 0 : Torn2));
    }
    // how badly each layout suits the triangles round a point: a wall that runs across a layout's diagonal pulls its picture long
    for (const int t : walls) { const uint16_t* const c = corners + 3 * t; float e[2][3]; for (int q = 0; q < 2; ++q) for (int i = 0; i < 3; ++i) e[q][i] = xyz[3 * c[q + 1] + i] - xyz[3 * c[0] + i];
        const double nx = e[0][1] * e[1][2] - e[0][2] * e[1][1], ny = e[0][2] * e[1][0] - e[0][0] * e[1][2], l = std::hypot(nx, ny) * 1.4142135623730951 + 1e-9; const auto bad = [](double v) { v = std::max(0., .75 - std::fabs(v)); return v * v; }; const double b1 = bad((nx + ny) / l), b2 = bad((nx - ny) / l); for (int q = 0; q < 3; ++q) { auto& s = suits[c[q]]; s[0] += static_cast<float>(l * b1); s[1] += static_cast<float>(l * b2); s[2] += static_cast<float>(l); } }
    double* const way = way_.data(); for (size_t k = 0; k < n; ++k) if (stands[k]) way[k] = diagonal(across[k] ? 2 : 1, g.x + xyz[3 * k], g.y + xyz[3 * k + 1]); for (const int t : walls) { const uint16_t* const c = corners + 3 * t; if (across[c[0]] != across[c[1]] || across[c[1]] != across[c[2]]) cuts.push_back(t); } // cuts: where two owners meet
    const auto cover = [&] { for (const int t : cuts) { const uint16_t* const c = corners + 3 * t; if (suits[c[0]][1] + suits[c[1]][1] + suits[c[2]][1] < static_cast<float>(kCover) * (suits[c[0]][2] + suits[c[1]][2] + suits[c[2]][2]) && !((flags[c[0]] | flags[c[1]] | flags[c[2]]) & (Top | Torn2))) for (int e = 0; e < 3; ++e) flags[c[e]] |= Torn1; } }; cover(); // layout 2 shows the rock there
    uint32_t *const light = p.light.data(), *const mix = p.mix.data(); float *const near_ = p.near_.data(), *const wide = p.wide.data(); const OwnLight& slow = own_light();
    for (size_t k = 0; k < n; ++k) if (flags[k] && asked(k)) { const double X = g.x + xyz[3 * k], Y = g.y + xyz[3 * k + 1]; if (flat[k]) on_top(1, X, Y, small, flags[k] & Near ? nullptr : &patch[k], &near_[2 * k]); else on_wall(1, p.kind, stands[k] ? way[k] : diagonal(1, X, Y), X, Y, xyz[3 * k + 2], small, &near_[2 * k]); }
    // Where layout 1 jumps far and layout 2 changes its way on the same triangle or right beside it, neither can show the rock (seen at the foot of a steep mountain, 2026-12-31): there layout 2 goes on past the jump first, as the grounds have it or from above
    static thread_local std::vector<int> jumps; jumps.clear(); const double metres = kWall * kTimes1 / small, limit = kTear * kTear;
    for (const int t : mine) { const uint16_t* const c = corners + 3 * t; if (!asked(c[0]) || !asked(c[1]) || !asked(c[2])) continue; for (int e = 0; e < 3; ++e) { const size_t a = c[e], b = c[e == 2 ? 0 : e + 1]; const double u = (near_[2 * a] - near_[2 * b]) * metres, v = (near_[2 * a + 1] - near_[2 * b + 1]) * metres, x = xyz[3 * a] - xyz[3 * b], y = xyz[3 * a + 1] - xyz[3 * b + 1], z = xyz[3 * a + 2] - xyz[3 * b + 2]; if (u * u + v * v > limit * (x * x + y * y + z * z)) { jumps.push_back(t); break; } } }
    static thread_local std::vector<uint8_t> since_; since_.assign(n, 0); const auto tall_ = [&](size_t k) { return std::hypot(static_cast<double>(rises[2 * k]), static_cast<double>(rises[2 * k + 1])) > kTall * 2. * reach(g.step); };
    if (!jumps.empty()) {
        static thread_local std::vector<uint8_t> line_, up_; line_.assign(n, 0); for (const int t : jumps) for (int e = 0; e < 3; ++e) line_[corners[3 * t + e]] = 1; bool any = false;
        for (int again = 0; again < kPast; ++again) {
            up_.assign(above, above + n); std::memcpy(more, flags, n); bool some = false; for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (!(line_[c[0]] | line_[c[1]] | line_[c[2]])) continue; const int a = way2(c[0]), b = way2(c[1]), d = way2(c[2]); if (a == b && b == d) continue; const bool grounds = a == 2 || b == 2 || d == 2; if (!grounds && (tall_(c[0]) || tall_(c[1]) || tall_(c[2]))) continue; some = any = true; for (int e = 0; e < 3; ++e) if (grounds) more[c[e]] |= Top; else up_[c[e]] = 1; }
            if (!some) break; for (size_t k = 0; k < n; ++k) if (more[k] & Top && !(flags[k] & Top)) since_[k] = static_cast<uint8_t>(again + 1); std::memcpy(flags, more, n); std::memcpy(above, up_.data(), n);
        }
        if (any) {
            std::memcpy(line_.data(), flags, n); ring(Top, Near); ring(Near, Near); for (size_t k = 0; k < n; ++k) { if (flat[k] && flags[k] & Near && !(line_[k] & Near)) on_top(1, g.x + xyz[3 * k], g.y + xyz[3 * k + 1], small, nullptr, &near_[2 * k]); flags[k] &= static_cast<uint8_t>(~(Torn1 | Torn2)); }
            for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; const uint8_t what = static_cast<uint8_t>((same1(c[0], c[1]) && same1(c[1], c[2]) ? 0 : Torn1) | (way2(c[0]) == way2(c[1]) && way2(c[1]) == way2(c[2]) ? 0 : Torn2)); if (what) for (int e = 0; e < 3; ++e) flags[c[e]] |= what; }
            cover();
        }
        for (const int t : jumps) if (const uint16_t* const c = corners + 3 * t; !((flags[c[0]] | flags[c[1]] | flags[c[2]]) & Torn2)) for (int e = 0; e < 3; ++e) flags[c[e]] |= Torn1;
    }
    // runs: a wall that suits layout 1 alone. Asked by how the land rises, which is the same in every piece, and by the triangles round the point
    static thread_local std::vector<uint8_t> runs_, in2_, laid_, torn_; for (std::vector<uint8_t>* v : {&runs_, &in2_, &laid_, &torn_}) v->assign(n, 0); uint8_t *const runs = runs_.data(), *const in2 = in2_.data(), *const laid = laid_.data(), *const torn = torn_.data();
    for (size_t k = 0; k < n; ++k) if (stands[k] && suits[k][2] > 0) { const float x = rises[2 * k], y = rises[2 * k + 1], l = std::hypot(x, y) * 1.4142135f + 1e-6f, one = std::fabs(x + y) / l, two = std::fabs(x - y) / l; runs[k] = one > kAlong && two < kAcross && suits[k][0] < kFits * suits[k][2]; }
    const auto inside = [&](uint8_t* in, const auto& no) { std::memset(more, 0, n); for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (no(c[0]) || no(c[1]) || no(c[2])) more[c[0]] = more[c[1]] = more[c[2]] = 1; } for (size_t k = 0; k < n; ++k) in[k] = flags[k] && !more[k]; }; // the points where `no` is not so, nor at any point beside them
    const auto changes = [&](const uint8_t* in, uint8_t what) { for (const int* m = first_; m != last_; ++m) { const uint16_t* const c = corners + 3 * *m; if (in[c[0]] != in[c[1]] || in[c[1]] != in[c[2]]) for (int e = 0; e < 3; ++e) flags[c[e]] |= what, torn[c[e]] |= what; } };
    for (const std::vector<int>* v : {&jumps, &cuts}) for (const int t : *v) for (int e = 0; e < 3; ++e) torn[corners[3 * t + e]] = 1;
    // On such a wall layout 2 changes over to layout 1's diagonal. Where it does, layout 1 shows the rock: so not near a line where that one is torn
    inside(in2, [&](size_t k) { return torn[k] || (!runs[k] && way2(k) == 0); }); for (size_t k = 0; k < n; ++k) in2[k] = in2[k] && way2(k) == 0;
    changes(in2, Torn2); // from the way it has near the grounds it changes anyway
    if (patches) { // layout 1 in patches, where layout 2 is whole and suits the wall
        inside(laid, [&](size_t k) { if (!stands[k] || flat[k] || above[k] || flags[k] & (Top | Torn2)) return true; const float x = rises[2 * k], y = rises[2 * k + 1], v = std::max(0.f, .75f - std::fabs(in2[k] ? x + y : x - y) / (std::hypot(x, y) * 1.4142135f + 1e-6f)); return v * v >= static_cast<float>(kCovers) || suits[k][in2[k] ? 0 : 1] > kCoversAll * suits[k][2]; });
        for (size_t k = 0; k < n; ++k) if (laid[k]) { const double z = xyz[3 * k + 2]; patch[k] = patch_at(way[k] + (across[k] ? 5000 : 0), kUp * z, kLaid[p.kind].wide); if (across[k]) patch[k].x -= 5000; on_wall_patch(patch[k], p.kind, way[k], g.x + xyz[3 * k], g.y + xyz[3 * k + 1], z, small, &near_[2 * k]); }
        for (const int t : walls) { const uint16_t* const c = corners + 3 * t; const auto one = [&](size_t p, size_t q) { return laid[p] == laid[q] && (!laid[p] || (patch[p].i == patch[q].i && patch[p].j == patch[q].j)); }; if (!one(c[0], c[1]) || !one(c[1], c[2])) for (int e = 0; e < 3; ++e) flags[c[e]] |= Torn1; }
    }
    static thread_local std::vector<std::array<float, 2>> by_; draw_together(g, mine, cuts, since_, mine_, first ? g.l.near_ : g.l.wide, first ? static_cast<float>(kTimes1) : 1.f, by_);
    // Layout 2's own numbers, for the piece's points and for one more round it. Then how long both are pulled round each point, so that the better one shows the rock there (long1)
    const float by1 = g.own ? g.near_by - (static_cast<float>(kAsked) - 1) * static_cast<float>(g.step) : 0; const auto there = [&](size_t k) { return k < mine_ || (std::fabs(xyz[3 * k]) < by1 && std::fabs(xyz[3 * k + 1]) < by1); };
    for (size_t k = 0; k < n; ++k) if (flags[k] && there(k)) {
        const double X = g.x + xyz[3 * k], Y = g.y + xyz[3 * k + 1]; if (!(flags[k] & Top)) { if (above[k]) on_top(2, X, Y, small, nullptr, &wide[2 * k]); else on_wall(2, p.kind, diagonal(in2[k] ? 1 : 2, X, Y), X, Y, xyz[3 * k + 2], small, &wide[2 * k]); }
        else if (k < mine_) for (size_t e = 0; e < 2; ++e) { if (first) wide[2 * k + e] = static_cast<float>(g.l.near_[2 * k + e] * kTimes1); if (since_[k]) wide[2 * k + e] += by_[k][e]; } // the grounds read this layout too: where nothing is drawn together it stays as it is, to the last bit
    }
    static thread_local std::vector<std::array<float, 4>> long_; long_.assign(n, {}); std::array<float, 4>* const long1 = long_.data(); constexpr uint8_t kSet = Top | Torn1 | Torn2; // there is no choice at such a point
    for (const int t : walls) { const uint16_t* const c = corners + 3 * t; if ((flags[c[0]] & kSet && flags[c[1]] & kSet && flags[c[2]] & kSet) || !there(c[0]) || !there(c[1]) || !there(c[2])) continue;
        const double a = pulled(xyz, c, near_, kTimes1, kWall / small), b = (flags[c[0]] | flags[c[1]] | flags[c[2]]) & Top ? 0 : pulled(xyz, c, wide, 1, kWall2 / small), a2 = std::max(0., a - kPulled), b2 = std::max(0., b - kPulled);
        for (int e = 0; e < 3; ++e) { auto& q = long1[c[e]]; if (a > 0) q[0] += static_cast<float>(a2 * a2), q[1] += 1; if (b > 0) q[2] += static_cast<float>(b2 * b2), q[3] += 1; } }
    for (size_t k = 0; k < mine_; ++k) if (flags[k]) { // the piece's own points: nobody sees the others
        const uint8_t f = flags[k]; auto& s = share[k]; const double X = g.x + xyz[3 * k], Y = g.y + xyz[3 * k + 1], z = xyz[3 * k + 2];
        if (const int r = s[static_cast<size_t>(r1)]; r) {
            int one; // so much of the rock reads layout 1, the rest layout 2
            if (f & (Top | Torn2)) one = f & Torn1 && !(f & Torn2) ? 0 : r; else if (f & Torn1) one = 0;
            else if (flat[k] && !(f & Near)) one = static_cast<int>(r * std::max(0., std::min(1., (patch[k].edge - .5) / kPatchEdge)) * (.5 + .5 * noise(X / 7.7, Y / 7.7, 33)));
            else if (flat[k]) { const double a = std::pow(noise(X / 9.1, Y / 9.1, 33), 3), b = std::pow(noise(X / 8.2, Y / 8.2, 34), 3); one = static_cast<int>(r * a / (a + b + 1e-9)); }
            else { // both layouts show on most faces, each the more the better its diagonal runs along the face, and in patches one or the other leads: the same picture at two sizes and two tilts
                const auto& q = suits[k]; const auto& l = long1[k]; const double all = q[2] + 1e-9, of1 = q[across[k] ? 1 : 0] / all + kPulledTells * l[0] / std::max(1.f, l[1]), of2 = q[in2[k] ? 0 : 1] / all + kPulledTells * l[2] / std::max(1.f, l[3]), both = 1 - std::fabs(of1 - of2) / (of1 + of2 + .06); // both: 1 where the face suits the two alike, near 0 where only one of them fits
                const double lead = std::exp(kLead * both * (.7 * noise((X - .7 * z) / 12, (Y + .8 * z) / 12, 31) + 1.3 * noise((X + .8 * z) / 41, (Y - .6 * z) / 41, 32) - 1)), a1 = lead * (laid[k] ? kLaid[p.kind].lead : 1) / (of1 + kSuits), a2 = 1 / (lead * (of2 + kSuits)); one = static_cast<int>(r * a1 / (a1 + a2) * (laid[k] ? std::max(0., std::min(1., (patch[k].edge - .5) / kLaid[p.kind].edge)) : 1));
            }
            s[static_cast<size_t>(r1)] = one; s[static_cast<size_t>(r2)] = r - one;
        }
        mix[k] = (g.l.mix[k] & 0xFF000000u) | static_cast<uint32_t>(s[0]) | static_cast<uint32_t>(s[1]) << 8 | static_cast<uint32_t>(s[2]) << 16;
        if (const int r = lit ? g.rock[k].much : 255; r) {
            const double one = s[static_cast<size_t>(r1)], two = s[static_cast<size_t>(r2)], much = one + two, own = much > 0 ? (one * slow.at(p.kind, near_[2 * k] * kTimes1, near_[2 * k + 1] * kTimes1) + two * slow.at(p.kind, wide[2 * k], wide[2 * k + 1])) / much : 0;
            const auto [red, green, blue] = colour_at(p.kind, X, Y, z, own); const int c[3] = {red, green, blue}; light[k] = blend(light[k], c, r);
        }
    }
    whole_pictures(corners, mine, mine_, xyz, near_, static_cast<float>(kTimes1), share, static_cast<size_t>(r1), flags, 0); whole_pictures(corners, mine, mine_, xyz, wide, 1, share, static_cast<size_t>(r2), flags, Top);
}
// The same for a loaded piece without a part for its rock, where three grounds matter (only AtlasVI's editor asks, until the map is saved): these three stay as they are and read layout 2, and just one place, r, is rock and has layout 1 for itself.
// p: every point of the piece
inline void fill_alone(const Ground& g, const uint8_t* of, int r, bool lit, double small, Part& p)
{
    const size_t n = static_cast<size_t>(g.n); p.light.assign(g.l.light, g.l.light + n); p.mix.assign(g.l.mix, g.l.mix + n); p.near_.assign(g.l.near_, g.l.near_ + 2 * n); p.wide.assign(g.l.wide, g.l.wide + 2 * n);
    static thread_local std::vector<uint8_t> mine, flat, stands; static thread_local std::vector<int> its, walls; static thread_local Ways along; mine.assign(n, 0); its.clear();
    for (int t = 0; t < g.triangles; ++t) if (of[t] == p.kind + 1) { its.push_back(t); for (int e = 0; e < 3; ++e) mine[g.corners[3 * t + e]] = 1; }
    lying(g, its, mine, flat);
    { // Every hill for itself: seen from above there is no line on it where its picture jumps, and here no other layout covers one. Only cliffs are pulled too long that way, they are laid as walls
        static thread_local std::vector<int> area_; static thread_local std::vector<std::array<float, 2>> has_; area_.resize(n); has_.assign(n, {}); int* const area = area_.data(); for (size_t k = 0; k < n; ++k) area[k] = static_cast<int>(k);
        const auto root = [area](int k) { for (;;) { const int up = area[k]; if (up == k) return k; k = area[k] = area[up]; } };
        for (const int t : its) { const uint16_t* const c = g.corners + 3 * t; for (int e = 1; e < 3; ++e) { const int a = root(c[0]), b = root(c[e]); if (a != b) area[std::max(a, b)] = std::min(a, b); } }
        for (size_t k = 0; k < n; ++k) if (mine[k]) { auto& h = has_[static_cast<size_t>(root(static_cast<int>(k)))]; const float w = static_cast<float>(g.rock[k].much); h[0] += w; if (std::hypot(static_cast<double>(g.rises[2 * k]), static_cast<double>(g.rises[2 * k + 1])) > kCliff * 2. * reach(g.step)) h[1] += w; }
        for (size_t k = 0; k < n; ++k) if (mine[k]) { const auto& h = has_[static_cast<size_t>(root(static_cast<int>(k)))]; if (h[1] < kCliffs * h[0]) flat[k] = 1; }
    }
    walls.clear(); stands.assign(n, 0); for (const int t : its) { const uint16_t* const c = g.corners + 3 * t; if (!(flat[c[0]] | flat[c[1]] | flat[c[2]])) { walls.push_back(t); for (int e = 0; e < 3; ++e) stands[c[e]] = 1; } } ways(g, walls, stands, 1, along);
    static thread_local std::vector<std::array<int, 4>> share_; share_.assign(n, {});
    for (size_t k = 0; k < n; ++k) {
        const double X = g.x + g.xyz[3 * k], Y = g.y + g.xyz[3 * k + 1], z = g.xyz[3 * k + 2]; if (flat[k]) on_top(1, X, Y, small, nullptr, &p.near_[2 * k]); else on_wall(1, p.kind, stands[k] ? along.way[k] : diagonal(1, X, Y), X, Y, z, small, &p.near_[2 * k]);
        const uint32_t w = g.l.mix[k]; int v[4] = {static_cast<int>(w & 255), static_cast<int>(w >> 8 & 255), static_cast<int>(w >> 16 & 255), 0}; v[3] = std::max(0, 255 - v[0] - v[1] - v[2]); const int much = mine[k] ? g.rock[k].much : 0;
        if (much || v[r]) { // what the rock leaves is shared as the whole was; what there was of the ground that has no place goes to the one there is most of
            int top = r ? 0 : 1, rest = 255 - much; for (int e = 0; e < 4; ++e) if (e != r && v[e] > v[top]) top = e; v[top] += v[r]; for (int e = 0; e < 4; ++e) if (e != r && e != top) { v[e] = (v[e] * (255 - much) + 127) / 255; rest -= v[e]; } v[top] = std::max(0, rest); v[r] = much;
            p.mix[k] = (w & 0xFF000000u) | static_cast<uint32_t>(v[0]) | static_cast<uint32_t>(v[1]) << 8 | static_cast<uint32_t>(v[2]) << 16;
        }
        if (const int m = lit ? much : mine[k] * 255; m) { const auto [red, green, blue] = colour_at(p.kind, X, Y, z, own_light().at(p.kind, p.near_[2 * k] * kTimes1, p.near_[2 * k + 1] * kTimes1)); const int c[3] = {red, green, blue}; p.light[k] = blend(p.light[k], c, m); }
        share_[k][0] = much;
    }
    whole_pictures(g.corners, its, n, g.xyz, p.near_.data(), static_cast<float>(kTimes1), share_.data(), 0, mine.data(), 0);
}
// a triangle as the game keeps it: three places in its group (7 bits each) and the group. Not shown here: a point
constexpr uint32_t hidden(uint32_t v) { return (v & 127) * 0x4081u | (v & 0xFFE00000u); }

// ---- without a rock picture: land that has just been raised, in a piece without a rock part. Golden sand, coloured as the rock looks from afar; plain golden sand where the light of a point does not count
inline void from_afar(Shown s, double x, double y, double z, double often, bool light_counts, uint32_t* light, uint32_t* mix)
{
    if (!s.much) return; const int sand[3] = {255, 0, 0}; *mix = blend(*mix, sand, s.much); if (!light_counts) return;
    const Kind& q = kind_of(s.kind); const double shade = shade_at(x, y, z); const int c[3] = {as_picture(shade * q.afar[0] / often), as_picture(shade * q.afar[1] / often), as_picture(shade * q.afar[2] / often)}; *light = blend(*light, c, s.much);
}
}
