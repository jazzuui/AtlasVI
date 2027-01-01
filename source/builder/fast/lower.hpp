// lower.hpp: the pieces of ground with a point every 16 m stand a little lower wherever they would rise above the land.
// Seen from some 250 m on, it is these pieces that throw the sun's shadows, also on land that is drawn from a much finer one. With 16 m between two points their surface lies above the land in every hollow and at the foot of every steep hill, by 5 m and more, and what lies under it turned dark: spots beside a hill that belong to nothing.
// The game forgives a little more than 4 m, measured along the way to the sun. So no place of such a piece may stand higher than kFine above the land or the sea, whichever way its squares are cut; where one does, the corners round it go down, the nearest one the most.
// Only a function of the place: two pieces beside each other still meet, and AtlasVI's editor does the same while land is raised (plugin\lowered.inl).
#pragma once
#include <algorithm>
#include <vector>
namespace lower {
constexpr int kStep = 16, kLook = 4, kParts = kStep / kLook, kSide = kParts + 1; // metres between two points of such a piece, and between two looks at the land; looks along one side of a square
constexpr float kFine = .7f, kMost = 8, kShore = .5f; // metres: so much above the land does no harm; no point goes down further than this, or small steep hills would shrink from afar; and dry land stays dry
struct Look { float share[4], sum; }; // how much of each corner is in the surface at one look, and all of these squared
inline const Look* looks() // for both ways to cut a square: from the south-west to the north-east, and the other one
{
    static const std::vector<Look> all = [] { std::vector<Look> o; for (int cut = 0; cut < 2; ++cut) for (int j = 0; j < kSide; ++j) for (int i = 0; i < kSide; ++i) { const float a = static_cast<float>(i) / kParts, b = static_cast<float>(j) / kParts; Look q{}; // south-west, south-east, north-east, north-west
        if (cut == 0) { q.share[0] = 1 - std::max(a, b); q.share[1] = std::max(0.f, a - b); q.share[2] = std::min(a, b); q.share[3] = std::max(0.f, b - a); } else { q.share[0] = std::max(0.f, 1 - a - b); q.share[1] = std::min(a, 1 - b); q.share[2] = std::max(0.f, a + b - 1); q.share[3] = std::min(b, 1 - a); }
        for (const float s : q.share) q.sum += s * s; o.push_back(q); } return o; }();
    return all.data();
}
// h: the land at the kSide x kSide looks of one square, row after row from the south-west on. want: how far down its corners have to go, at least what it says already; the same order as above
inline void square(const float* h, float* const want[4])
{
    const float z[4] = {h[0], h[kSide - 1], h[kSide * kSide - 1], h[kSide * (kSide - 1)]}; const Look* q = looks();
    for (int cut = 0; cut < 2; ++cut) for (int i = 0; i < kSide * kSide; ++i, ++q) { const float much = z[0] * q->share[0] + z[1] * q->share[1] + z[2] * q->share[2] + z[3] * q->share[3] - std::max(h[i], 0.f) - kFine; if (much > 0) for (int c = 0; c < 4; ++c) *want[c] = std::max(*want[c], much * q->share[c] / q->sum); }
}
inline float of(float want, float z) { return std::min({want, kMost, z > 0 ? std::max(0.f, z - kShore) : kMost}); } // how far a point goes down that lies on land z high
// land(x, y): the height of the land, metres from the south-west corner of a piece of n x n squares on. down: how far each of its (n + 1) x (n + 1) points goes down
template <class F> void points(F land, int n, float* down)
{
    const size_t w = static_cast<size_t>(n) + 1; std::fill(down, down + w * w, 0.f); float h[kSide * kSide], none = 0;
    for (int j = -1; j <= n; ++j) for (int i = -1; i <= n; ++i) {
        for (int b = 0; b < kSide; ++b) for (int a = 0; a < kSide; ++a) h[b * kSide + a] = land(i * kStep + a * kLook, j * kStep + b * kLook);
        const auto at = [&](int a, int b) { return a < 0 || b < 0 || a > n || b > n ? &none : down + static_cast<size_t>(b) * w + static_cast<size_t>(a); }; float* const want[4] = {at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}; square(h, want);
    }
    for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) { float& d = down[static_cast<size_t>(j) * w + static_cast<size_t>(i)]; d = of(d, land(i * kStep, j * kStep)); }
}
}
