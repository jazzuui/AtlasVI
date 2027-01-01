// shade.cpp: soft light and dark on a finished piece of ground, patches of moss, and pictures that lie as large as in the game and are bent a little, so that their repeats do not stand in straight rows.
// How much light and moss a point has: shade.hpp. Where the pictures lie: bend.hpp
#define NOMINMAX
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include "shade.hpp"

using namespace std;
using namespace shade;

// where the points of a finished piece stand
struct Places {
    const uint8_t* list;
    float low[3], unit[3];
    int ax[3]{};
    bool good = false;
    Places(const uint8_t* points, const int* off) : list(points + off[0])
    {
        static const int AXES[3][3] = {{2, 1, 0}, {2, 0, 1}, {0, 1, 2}};
        int code;
        memcpy(&code, points + 108, 4);
        if (code < 0 || code > 2)
            return;
        memcpy(ax, AXES[code], sizeof ax);
        memcpy(low, points + 96, 12);
        memcpy(unit, points + 112, 12);
        good = true;
    }
    void at(size_t i, double* p) const
    {
        uint64_t q;
        memcpy(&q, list + 8 * i, 8);
        p[ax[0]] = low[0] + (double)(q >> 8 & 0xFFFFFF) * unit[0];
        p[ax[1]] = low[1] + (double)((q & 0xFF) | (q >> 32 & 0xFFFF) << 8) * unit[1];
        p[ax[2]] = low[2] + (double)(q >> 48) * unit[2];
    }
};

static void put(uint8_t* points, const int* off, size_t i, const float* near_, const float* wide)
{
    memcpy(points + off[6] + 8 * i, near_, 8);
    memcpy(points + off[7] + 8 * i, wide, 8);
}

// points, n: what ground_grid made; off: where its lists begin; x y: where the piece's middle lies in the world; step: metres from point to point; flat: how deep the untouched sea bed lies; c: a Numbers
extern "C" __declspec(dllexport) int ground_shade(uint8_t* points, int n, const int* off, double x, double y, int step, float flat, const float* c, int count)
{
    if (count != (int)(sizeof(Numbers) / sizeof(float)))
        return -1;
    Numbers N;
    memcpy(&N, c, sizeof N);
    const Places places(points, off);
    if (!places.good)
        return -2;
    const Laid laid(N, step);
    for (size_t i = 0; i < (size_t)n; i++) {
        double p[3];
        places.at(i, p);
        const double X = x + p[0], Y = y + p[1];
        // its grounds and its light
        const float up = over_the_bed((float)p[2], flat);
        uint8_t* const mix = points + off[4] + 4 * i;
        Place place = place_of(N, X, Y, step);
        if (mossy(mix))
            patches(mix, place.moss = moss_at(X, Y, step));
        light_of(N, place, up, mix, points + off[3] + 4 * i, as_picture);
        // the pictures
        float near_[2], wide[2];
        laid.at(X, Y, up, near_, wide);
        put(points, off, i, near_, wide);
    }
    return n;
}

// the same for maps whose paint has no soft light (no "soft" in their piece.json): only the pictures, all of them as near ones, for their paint has no fewer repeats afar either
extern "C" __declspec(dllexport) int ground_bend(uint8_t* points, int n, const int* off, double x, double y, float flat)
{
    const Places places(points, off);
    if (!places.good)
        return -2;
    const Laid laid;
    for (size_t i = 0; i < (size_t)n; i++) {
        double p[3];
        places.at(i, p);
        float near_[2], wide[2];
        laid.at(x + p[0], y + p[1], over_the_bed((float)p[2], flat), near_, wide);
        put(points, off, i, near_, wide);
    }
    return n;
}

// the same question for any places, for whoever builds something out of Python that goes on where the land stops (the rims of roads). at: x, y, z of each in the world; step: how far its points stand apart (2: like the land up to 600 m);
// c: the Numbers of the map, or null for a map without soft light. out: four numbers each, two for list 28 and two for list 29
extern "C" __declspec(dllexport) int ground_laid(const double* at, int n, int step, float flat, const float* c, int count, float* out)
{
    if (c && count != (int)(sizeof(Numbers) / sizeof(float)))
        return -1;
    Numbers N{};
    if (c)
        memcpy(&N, c, sizeof N);
    const Laid laid = c ? Laid(N, step) : Laid();
    for (size_t i = 0; i < (size_t)n; i++)
        laid.at(at[3 * i], at[3 * i + 1], over_the_bed((float)at[3 * i + 2], flat), out + 4 * i, out + 4 * i + 2);
    return n;
}
