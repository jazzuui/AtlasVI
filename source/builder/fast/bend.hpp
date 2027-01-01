// bend.hpp: where the pictures of the ground lie at a place of the map. Both layouts of a point are pushed aside by soft waves, each by waves of its own, so no repeat of a picture stands in a straight row with the next,
// and where two grounds mix their repeats never meet twice in the same way. Only a function of the place: pieces beside each other fit, and near and far ones too.
// The builder asks it (shade.cpp), and AtlasVI's editor can ask the same while land is being raised and painted, so nothing moves when a map is saved.
// The waves run one way and push the other way, across: a picture is turned and slanted a little by that but stays as large as it is. For the same pull this moves the repeats against each other much further than noise does:
// the noise that was here before 2026-12-31 (up to 12 m) made a picture longer or shorter by more than 1.56 times on every twentieth metre and by 4 times at some places. These stay under 1.2 and 1.3, and the rows are broken as well.
#pragma once
#include <cmath>
#pragma float_control(precise, on, push)        // some files are compiled with /fp:fast: the same place must give the same bits in all of them
namespace laying {                              // not "bend": the editor has a function of that name
struct Wave { double pull, wide, way, start; };  // how much it pulls (.05: 5 %), metres from one crest to the next, which way it runs (degrees from east to north), where it begins (radians)
constexpr int kWaves = 4;                        // a layout. The points stand 2 m apart and what lies between them is a straight line: a wave must be ten times as long at least
constexpr Wave kOne[kWaves] = {{.0784, 21, 20, .3}, {.0784, 31, 78, 1.9}, {.0784, 46, 136, 4}, {.0523, 90, 45, 2.2}};          // layout 1: grass, a picture every 4 m
constexpr Wave kTwo[kWaves] = {{.0784, 29, 102, 1.3}, {.0784, 44, 161, 3.9}, {.0784, 63, 40, .7}, {.0523, 127, 128, 5.2}};     // layout 2: sand and leaves, every 5.6 m
constexpr double kNear = 512, kSecond = 5.6, kTurn = 31;        // layout 1: so many metres are 1 (the paint shows it 128 times as often: 4 m a picture); layout 2: metres a picture, and by how many degrees it is turned

inline double sine(double turns)                 // as round as a sine to a thousandth, and many times as quick. turns: 1 = once round
{
    const double t = turns - std::floor(turns + .5), p = t * (8 - 16 * std::fabs(t));
    return p * (.775 + .225 * std::fabs(p));
}

struct Way { double x, y, start, dx, dy; };      // a wave made ready: turns a metre to the east and to the north, turns at the beginning, and how many metres it pushes east and north
struct Ways {
    Way one[kWaves], two[kWaves];
    Ways() { for (int i = 0; i < kWaves; i++) one[i] = of(kOne[i]), two[i] = of(kTwo[i]); }
    static Way of(const Wave& w)
    {
        const double a = w.way * .017453292519943295, much = w.pull * w.wide / 3.141592653589793;        // the slope of what it pushes is twice its pull: half of it slants, half of it turns
        return {std::cos(a) / w.wide, std::sin(a) / w.wide, w.start / 6.283185307179586, -std::sin(a) * much, std::cos(a) * much};
    }
};
inline const Ways WAYS;

struct Push { double x, y; };                    // metres to the east and to the north
inline Push push(const Way* w, double X, double Y)
{
    Push o{0, 0};
    for (int i = 0; i < kWaves; i++) {
        const double s = sine(X * w[i].x + Y * w[i].y + w[i].start);
        o.x += s * w[i].dx, o.y += s * w[i].dy;
    }
    return o;
}

// X, Y: metres on the map. up: 0 on the untouched sea bed, where everything stays straight as in the empty pieces beside this one, 1 on land. often: which part of its repeats a picture keeps in pieces for afar
// second, turn: how layout 2 lies (metres a picture, cosine and sine of its turn). near_, wide: the point's two numbers in list 28 and in list 29
struct Second { double metres = kSecond, c = std::cos(kTurn * .017453292519943295), s = std::sin(kTurn * .017453292519943295); };
inline void lay(double X, double Y, double up, double often, const Second& second, float* near_, float* wide)
{
    X = std::round(X * 256) / 256, Y = std::round(Y * 256) / 256;       // a point is read out of 24 bits a side: neighbours see the same point a hundredth of a millimetre apart
    Push a{0, 0}, b{0, 0};
    if (up > 0)
        a = push(WAYS.one, X, Y), b = push(WAYS.two, X, Y);
    near_[0] = static_cast<float>((X + up * a.x) / kNear * often), near_[1] = static_cast<float>(-(Y + up * a.y) / kNear * often);
    const double u = X + up * b.x, v = Y + up * b.y;
    wide[0] = static_cast<float>((u * second.c - v * second.s) / second.metres * often), wide[1] = static_cast<float>(-(u * second.s + v * second.c) / second.metres * often);
}
}
#pragma float_control(pop)
