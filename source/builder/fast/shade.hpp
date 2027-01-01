// shade.hpp: soft light and dark on the ground: how much light a point has, and where sand with moss has more of its moss and where less. Every point asks for its own place in the world, so pieces of all sizes fit to each
// other, beside each other and near and far. Where the pictures lie at a place: bend.hpp. shade.cpp gives all this to finished pieces. AtlasVI's editor asks the same functions while land is being raised and painted (plugin\rock.inl), so nothing changes its colour when a map is saved.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>
#include "bend.hpp"

namespace shade {
struct Ways {
    float x[256], y[256];
    Ways() { for (int i = 0; i < 256; i++) x[i] = std::cos(static_cast<float>(i) * 6.2831853f / 256), y[i] = std::sin(static_cast<float>(i) * 6.2831853f / 256); }
};
inline const Ways WAYS;

inline uint32_t scatter(int x, int y, int k)
{
    uint32_t h = static_cast<uint32_t>(x) * 374761393u + static_cast<uint32_t>(y) * 668265263u + static_cast<uint32_t>(k) * 2246822519u;
    h = (h ^ h >> 13) * 1274126177u;
    return h ^ h >> 16;
}

// soft noise between about -1 and 1. size: metres from one bump to the next; k: another noise for every number
inline float noise(double x, double y, double size, int k)
{
    x /= size, y /= size;
    const double fx = std::floor(x), fy = std::floor(y);
    const int a = static_cast<int>(fx), b = static_cast<int>(fy);
    const float u = static_cast<float>(x - fx), v = static_cast<float>(y - fy);
    const auto at = [&](int i, int j) { const uint32_t h = scatter(a + i, b + j, k) & 255; return WAYS.x[h] * (u - static_cast<float>(i)) + WAYS.y[h] * (v - static_cast<float>(j)); };
    const float p = u * u * u * (u * (u * 6 - 15) + 10), q = v * v * v * (v * (v * 6 - 15) + 10);
    return 1.5f * ((at(0, 0) * (1 - p) + at(1, 0) * p) * (1 - q) + (at(0, 1) * (1 - p) + at(1, 1) * p) * q);
}

// a patch of this size, seen through points that stand `step` metres apart: what is finer than they can show goes out softly
inline float patch(double X, double Y, double size, int k, int step)
{
    static const double C[4] = {1, .7986355, .2756374, -.3584206}, S[4] = {0, .6018150, .9612617, .9335598};      // every size is turned another way
    if (step > 3 * size)
        return 0;
    const int q = std::max(1, std::min(6, static_cast<int>(std::ceil(2. * step / size))));
    const double x = X * C[k] - Y * S[k], y = X * S[k] + Y * C[k];
    if (q == 1)
        return noise(x, y, size, 20 + k);
    float t = 0;
    for (int j = 0; j < q; j++)
        for (int i = 0; i < q; i++)
            t += noise(x + step * ((i + .5) / q - .5), y + step * ((j + .5) / q - .5), size, 20 + k);
    return t / static_cast<float>(q * q);
}

struct Numbers {                    // moulds.SOFT, in this order; <world>\ground\piece.json has them as "soft"
    float often;                    // the light of a point times this multiplies the colour of the pictures
    float level[3];                 // all greens together (red, green, blue; 1 = as the picture is)
    float slow[3];                  // how much the slow changes count that are 520, 190 and 70 m wide
    float lush[3], fresh[3];        // what they lead to
    float size[3], weight[3];       // the patches: metres, and how much each size counts
    float dark[3], light[3];        // what they lead to
    float sand_dark[3], sand_light[3], sand[2];     // the same for the two kinds of sand, and how much the slow changes and the patches count there
    float bend[2], small[2];        // the pictures are pushed about by so many metres, over so many metres; a second, smaller bend
    float second[2];                // sand and the jungle's floor: how many metres one picture covers, and by how many degrees it is turned (grass: 4 m, not turned)
    float far_[2];                  // how much of a picture's repeats is left in pieces with a point every 4 m, and in coarser ones
};

// a fourth size of patches, as small as points 2 m apart can show it. Grass had such spots in its picture, and they stood in rows; here no spot comes twice. Not one of the Numbers: every map has it from its next save on
constexpr float kSmall = 5.5f, kSmallWeight = .42f;

constexpr float kMossHalf = .55f;                // moss as thick as this is as light as its picture, thinner moss a little lighter and thicker moss darker: all together a big area is as light as with the same moss everywhere
struct Place { float slow = 0, quick = 0, moss = kMossHalf; };     // what the light of a point has from its place: from -1 to 1. It stays the same whatever becomes of the land there. moss: moss_at(), only needed where the ground is mossy()

inline Place place_of(const Numbers& N, double X, double Y, int step)
{
    const double a = X + 60 * noise(X, Y, 230, 11), b = Y + 60 * noise(X, Y, 230, 12);
    const float slow = std::max(-1.f, std::min(1.f, N.slow[0] * noise(a, b, 520, 1) + N.slow[1] * noise(a, b, 190, 2) + N.slow[2] * noise(a, b, 70, 3)));
    float quick = 0;
    for (int e = 0; e < 3; e++)
        quick += N.weight[e] * patch(X, Y, N.size[e], e, step);
    if (static_cast<float>(step) < kSmall)       // from 600 m on nobody sees them
        quick += kSmallWeight * patch(X, Y, kSmall, 3, step);
    return {slow, std::max(-1.f, std::min(1.f, quick)), kMossHalf};
}

// Where the pictures lie at a place of a map: a point's two numbers in list 28 (layout 1) and in list 29 (layout 2). The one rule for the builder, for AtlasVI's editor while land is being raised, and for whatever goes on where the land stops
// (the rims of roads): ask it and the pictures fit. step: metres from point to point; up: over_the_bed(). Laid(): for maps without soft light, their pictures have the same size near and far
struct Laid {
    laying::Second second;
    double often = 1;
    Laid() = default;
    Laid(const Numbers& N, int step) : second{N.second[0], std::cos(N.second[1] * .017453292519943295), std::sin(N.second[1] * .017453292519943295)}, often(step < 4 ? 1.f : step < 8 ? N.far_[0] : N.far_[1]) {}
    void at(double X, double Y, float up, float* near_, float* wide) const { laying::lay(X, Y, up, often, second, near_, wide); }
    // does a point of a finished piece lie by this rule? Not in maps that an older version saved. Near the sea bed the old rule and this one are the same: only land can tell
    bool fits(double X, double Y, float up, const float* near_, const float* wide) const
    {
        if (up < 1)
            return true;
        float a[2], b[2];
        at(X, Y, up, a, b);
        return std::fabs(a[0] - near_[0]) + std::fabs(a[1] - near_[1]) < .05 / laying::kNear && std::fabs(b[0] - wide[0]) + std::fabs(b[1] - wide[1]) < .05 / second.metres;
    }
};

inline float over_the_bed(float z, float flat) { return std::max(0.f, std::min(1.f, (z - flat) / 20)); }      // 0 on the untouched sea bed: there everything is as in the empty pieces beside this one

// Sand with moss. Its moss lay in dark tufts in the picture, and the tufts in rows on the land. Now the picture is the same everywhere (Canvas tools\leaves.py), and the place says how much of it there is, from a few leaves on bare sand to a
// thick mat: patches of all sizes and shapes, none of them twice. The rest is golden sand. The paint mixes the two by the heights in their pictures, so the edge of a patch is as ragged as its leaves
constexpr float kMossSize[4] = {110, 33, 12.5f, 4.8f}, kMossWeight[4] = {.5f, .7f, .8f, 1};        // metres, and how much each size counts. Points 2 m apart can't show smaller ones
constexpr float kMossMore = .1f, kMossSoft = 2.8f, kMossLeast = .4f;                                  // more: thicker everywhere; soft: how far it is from the barest places to the thickest; least: what stays in the barest
constexpr float kMossDark[3] = {.28f, .3f, .33f};                                                     // so much of the light (red, green, blue) comes or goes with it

inline float moss_at(double X, double Y, int step)      // 0 to 1: how thick it is there
{
    const int q = std::max(1, std::min(6, step / 2));   // pieces for afar: as much as there is on average round their points
    float t = 0;
    for (int j = 0; j < q; j++)
        for (int i = 0; i < q; i++) {
            const double x = X + step * ((i + .5) / q - .5), y = Y + step * ((j + .5) / q - .5), a = x + 2 * noise(x, y, 9, 43), b = y + 2 * noise(x, y, 9, 44);
            const float n = kMossWeight[0] * noise(x, y, kMossSize[0], 45) + kMossWeight[1] * noise(a, b, kMossSize[1], 40) + kMossWeight[2] * noise(.8 * a - .6 * b, .6 * a + .8 * b, kMossSize[2], 41)
                          + kMossWeight[3] * noise(.6 * x + .8 * y, .6 * y - .8 * x, kMossSize[3], 42);
            const float v = std::max(0.f, std::min(1.f, (n + kMossMore) / kMossSoft + .5f));
            t += v * v * (3 - 2 * v);
        }
    return t / static_cast<float>(q * q);
}

// w: how the ground is mixed at a place: golden sand, sand with moss, grass (the rest is leaves). Only where sand of both kinds is a good part of it are there patches, and all of them where it is nearly everything: a little moss in a meadow
// stays as it is
inline float sandy(const uint8_t* w) { return std::max(0.f, std::min(1.f, static_cast<float>(w[0] + w[1] - 90) / 115.f)); }
inline bool mossy(const uint8_t* w) { return w[1] && w[0] + w[1] > 90; }      // does one have to ask moss_at() here at all?

// w: as it was painted. thick: moss_at(). Moss that is not there becomes golden sand
inline void patches(uint8_t* w, float thick)
{
    const int moss = static_cast<int>(static_cast<float>(w[1]) * (1 - sandy(w) * (1 - kMossLeast) * (1 - thick)) + .5f);
    w[0] = static_cast<uint8_t>(std::min(255, w[0] + w[1] - moss)), w[1] = static_cast<uint8_t>(moss);
}

// w: how the ground is mixed there, after patches(): sand, sand with moss, grass; the rest is leaves. out: red, green, blue, as the point keeps them. as_picture: light -> 0 to 1 as the game reads it out of a picture
template <class F>
void light_of(const Numbers& N, const Place& p, float up, const uint8_t* w, uint8_t* out, const F& as_picture)
{
    const float some = std::max(-1.f, std::min(1.f, N.sand[0] * p.slow + N.sand[1] * p.quick)), moss = static_cast<float>(w[1]) / 255.f * sandy(w) * (kMossHalf - p.moss), green = 1 - static_cast<float>(std::min(255, w[0] + w[1])) / 255.f;
    for (int e = 0; e < 3; e++) {
        const float l = N.level[e] * (p.slow < 0 ? 1 - (N.lush[e] - 1) * p.slow : 1 + (N.fresh[e] - 1) * p.slow) * (p.quick < 0 ? 1 - (N.dark[e] - 1) * p.quick : 1 + (N.light[e] - 1) * p.quick);
        const float s = (1 + up * (some < 0 ? (1 - N.sand_dark[e]) * some : (N.sand_light[e] - 1) * some)) * (1 + kMossDark[e] * moss);
        out[e] = static_cast<uint8_t>(std::max(0.f, std::min(255.f, 255 * as_picture((green * l + (1 - green) * s) / N.often) + .5f)));
    }
}

inline float as_picture(float v) { return v <= .0031308f ? 12.92f * v : 1.055f * std::pow(v, 1 / 2.4f) - .055f; }      // the game reads it as it reads a picture
}
