// land_arches.hpp: where a land out of land_maker.hpp gets arches of rock (arches.hpp, the Library's "Rock arches"): in front of its cliffs, over a beach, and in a desert beside the table mountains. The land itself stays as it is.
//   for (const Arch& a : arches(land, 0, 0)) ...   // the place as seen from the land's middle; the form is its number in arches_designs.inl
// The same land always gets the same arches. An arch has a side for the mountain (its own x < 0) and one for the sea; the way through it runs along its own y.
#pragma once
#include "land_maker.hpp"
#if defined(_MSC_VER)
#pragma float_control(precise, on, push)
#endif

namespace land_maker
{
struct Arch { float x = 0, y = 0, z = 0, turn = 0; int form = 0; float worth = 0; int kind = 0; }; // z: the ground it was drawn for, its feet go 20 m deeper; turn: degrees to the left; kind: 0 in the sea, 1 on a beach, 2 inland
struct Foot { signed char x0, x1, y0, y1; };                    // where it touches the ground, in metres
struct Form { Foot a, b; float l, r; unsigned char high, top, is; }; // the foot on the side of the mountain, the one towards the sea, the free way between them and how high that is, the top; is: 1 grows out of a mountain, 2 can stand all alone, 4 is made for the water, 8 is big
constexpr Form kForm[] = {
    {{-30, -9, -11, 14}, {7, 19, -7, 6}, -8.5f, 7.0f, 21, 40, 1 | 4},  {{-24, -6, -11, 12}, {6, 23, -11, 10}, -6.0f, 6.5f, 13, 25, 4},       {{-24, -16, -5, 4}, {15, 25, -6, 6}, -15.0f, 15.0f, 21, 30, 2 | 4 | 8}, {{-22, -6, -10, 10}, {8, 23, -10, 10}, -6.6f, 7.4f, 23, 36, 4},
    {{-14, -6, -6, 7}, {6, 14, -6, 5}, -5.0f, 5.5f, 10, 20, 2},       {{-35, -10, -14, 17}, {12, 19, -4, 5}, -10.9f, 11.1f, 18, 30, 1 | 4}, {{-26, -10, -12, 12}, {10, 26, -11, 11}, -9.0f, 9.0f, 13, 19, 4},     {{-32, -9, -6, 6}, {10, 27, -5, 5}, -8.5f, 10.0f, 17, 30, 4},
    {{-23, -7, -18, 20}, {7, 22, -17, 19}, -6.0f, 6.5f, 12, 23, 0},    {{-30, -10, -14, 17}, {-30, -10, -14, 17}, -9.0f, 30.0f, 16, 29, 1}, {{-26, -12, -8, 9}, {10, 30, -5, 5}, -11.5f, 9.0f, 15, 27, 4},      {{-22, -7, -9, 9}, {7, 19, -7, 7}, -6.5f, 7.5f, 13, 40, 2 | 4},
    {{-26, -8, -11, 10}, {8, 22, -10, 10}, -8.0f, 7.5f, 13, 25, 2},    {{-21, -11, -7, 3}, {11, 21, -6, 4}, -10.5f, 10.0f, 15, 26, 2},      {{-23, -6, -9, 10}, {6, 22, -10, 10}, -7.0f, 6.5f, 21, 32, 2 | 4},   {{-20, -7, -8, 8}, {7, 20, -8, 8}, -7.0f, 7.5f, 12, 30, 2 | 4},
    {{-38, -20, -12, 13}, {21, 38, -10, 10}, -20.0f, 20.5f, 22, 35, 2 | 4 | 8}, {{-19, -7, -8, 7}, {7, 18, -7, 7}, -7.0f, 6.5f, 12, 22, 2},  {{-23, -9, -10, 10}, {7, 26, -10, 11}, -8.5f, 7.0f, 14, 38, 4},      {{-22, -9, -16, -2}, {9, 22, 3, 14}, -8.5f, 9.0f, 13, 24, 2},
    {{-31, -10, -16, 18}, {6, 19, -10, 10}, -9.1f, 4.4f, 11, 42, 1},   {{-13, -6, -4, 4}, {6, 13, -3, 4}, -5.5f, 6.5f, 14, 23, 2},          {{-28, -16, -9, 9}, {16, 29, -8, 9}, -14.8f, 15.3f, 14, 27, 2 | 4 | 8},
};
constexpr int kForms = static_cast<int>(sizeof kForm / sizeof kForm[0]);
struct Under { float lo = 1e9f, hi = -1e9f, sum = 0; int n = 0; void add(float z) { lo = std::min(lo, z); hi = std::max(hi, z); sum += z; ++n; } float mean() const { return n ? sum / static_cast<float>(n) : 0; } };
struct Stood { float x, y, c, s; const Land* l; float at(float u, float v) const { return l->height(x + u * c - v * s, y + u * s + v * c); } }; // the ground seen from an arch: u towards the sea, v along its way
inline Under under(const Stood& q, const Foot& f, int nx = 4, int ny = 4) { Under o; for (int j = 0; j < ny; ++j) for (int i = 0; i < nx; ++i) o.add(q.at(mix(f.x0, f.x1, static_cast<float>(i) / static_cast<float>(nx - 1)), mix(f.y0, f.y1, static_cast<float>(j) / static_cast<float>(ny - 1)))); return o; }

inline bool tried(const Land& l, const Form& f, float x, float y, float way, bool inland, Arch& o) // does this form stand well there? worth: how well
{
    const Stood q{x, y, swing4(way), swing(way), &l}; Under p, ends; const float l0 = std::max(-14.f, f.l + 1), r0 = std::min(14.f, f.r - 1); for (int j = -2; j <= 2; ++j) for (int i = 0; i < 4; ++i) p.add(q.at(mix(l0, r0, static_cast<float>(i) / 3), 7 * static_cast<float>(j))); for (const float v : {-38.f, -28.f, 28.f, 38.f}) for (const float u : {l0 * .6f, r0 * .6f}) ends.add(q.at(u, v));
    const bool wet = p.hi < -1.3f; float z = 0; if (wet) { if (ends.hi > -.5f || p.lo < -15) return false; z = -.6f; o.kind = 0; } else { if (p.lo < (inland ? 2.4f : .75f) || p.hi - p.lo > 2.2f || (!inland && p.hi > 6)) return false; z = p.lo * .35f + p.mean() * .65f; if (ends.hi > z + 3.5f || ends.lo < z - 4) return false; o.kind = inland ? 2 : 1; } // a boat can go through, or somebody on foot
    const bool roof = f.b.x1 < 0; const Under a = under(q, f.a), b = roof ? Under{} : under(q, f.b); if (a.lo < z - 15.5f || (!roof && (b.lo < z - 15.5f || b.hi > z + 5))) return false; // every foot stands in the ground
    Under hill, sea; for (const float u : {-6.f, -16.f, -28.f}) for (const float v : {-14.f, 0.f, 14.f}) hill.add(q.at(static_cast<float>(f.a.x0) + u, v)); for (const float u : {12.f, 28.f, 50.f}) for (const float v : {-22.f, 0.f, 22.f}) sea.add(q.at(static_cast<float>(roof ? 14 : f.b.x1) + u, v));
    const float wall = std::max(hill.mean(), a.mean()) - z, top = static_cast<float>(f.top); if (a.hi > z + .8f * top) return false; if (f.is & 1) { if (a.mean() < z + 4 || wall < .30f * top || a.hi < z + 9) return false; } else if (!(f.is & 2) && a.mean() < z - (wet ? 4.f : 2.f)) return false;
    if (inland) { if (!(f.is & 2) && !(f.is & 1)) return false; } else if (sea.hi > (wet ? 1.f : 2.6f)) return false; // the sea lies open before it
    int rock = 0; for (const float v : {-10.f, 0.f, 10.f}) for (const float u : {-2.f, -10.f, -20.f}) { const float U = static_cast<float>(f.a.x0) + u + 8; rock += l.rocky(x + U * q.c - v * q.s, y + U * q.s + v * q.c); }
    o.x = x; o.y = y; o.z = z; o.turn = way; float w = 2.2f * part(wall / 26) + 1.3f * static_cast<float>(rock) / 9; w += wet ? .5f : inland ? 0.f : .8f; if (wet && a.hi > .5f) w += .6f; /* it hangs together with the land */ if (f.is & 4 && wet) w += .35f; if (f.is & 1 && wall > 12) w += .2f; if (inland) w += .8f * part((std::max(hill.hi, a.hi) - z) / 20); o.worth = w; return true;
}
inline std::vector<Arch> arches(const Land& l, float ax, float ay, int most = -1) // ax, ay: where one arrives; most: how many, -1: as many as such a land has usually
{
    std::vector<Arch> all, o; const float R = kReach[l.w.size], half = static_cast<float>(l.half) - 70; const uint32_t seed = lot(static_cast<int>(l.w.seed), l.w.style, 8123u); static constexpr int kMany[Sizes] = {2, 4, 6, 9, 14}; int many = kMany[l.w.size] + lot(1, 1, seed) % (l.w.size + 2u); if (l.w.style == Green || l.w.style == Tropical) many = std::max(1, many * 2 / 3); if (most >= 0) many = most; if (!many) return o;
    const int step = l.w.size >= Huge ? 16 : 8, side = static_cast<int>(2 * half) / step; const bool dry = l.w.style == Desert;
    for (int j = 0; j < side; ++j) for (int i = 0; i < side; ++i) {
        const float x = -half + static_cast<float>(i * step) + 4 * chance(i, j, seed + 1), y = -half + static_cast<float>(j * step) + 4 * chance(i, j, seed + 2), z = l.height(x, y); if (z < -13 || z > (dry ? 60.f : 7.f)) continue; if (away(x - ax, y - ay) < 70) continue;
        const float e = 18, gx = l.height(x + e, y) - l.height(x - e, y), gy = l.height(x, y + e) - l.height(x, y - e), g = away(gx, gy); const bool inland = z > 2.4f && std::min({l.height(x + 60, y), l.height(x - 60, y), l.height(x, y + 60), l.height(x, y - 60)}) > 1.5f; if (inland && !dry) continue; if (g < (inland ? 1.5f : 2.f)) continue; if (l.lake(x, y)) continue;
        const float down_ = bearing(-gy, -gx); Arch best; for (const float a : {0.f, -.06f, .06f}) { const uint32_t luck = lot(i, j, seed + 3 + static_cast<uint32_t>(100 * (a + 1))); for (int k = 0; k < 4; ++k) { const int f = static_cast<int>((luck >> (6 * k)) % static_cast<uint32_t>(kForms)); Arch t; if (!tried(l, kForm[f], x, y, down_ + a, inland, t)) continue; t.form = f; if (kForm[f].is & 8 && l.w.size < Large) t.worth -= .8f; t.worth += .8f * chance(i + 7 * k, j, seed + 4) + 1.5f * chance(f, 77, seed); /* every land has its own favourites */ if (t.worth > best.worth) best = t; } }
        if (best.worth > 0) all.push_back(best); }
    std::sort(all.begin(), all.end(), [](const Arch& a, const Arch& b) { return a.worth != b.worth ? a.worth > b.worth : a.x != b.x ? a.x < b.x : a.y < b.y; }); if (all.size() > 9000) all.resize(9000);
    int used[kForms]{}, kinds[3]{}; const float gap = std::clamp(.30f * R, 170.f, 900.f); const auto pick = [&](const Arch* beside, bool first) { // the best place that is left: never two alike, one of them not far from where one arrives, and some where one can walk or drive through
        int take = -1; float most_ = -1e9f; for (size_t k = 0; k < all.size(); ++k) { const Arch& a = all[k]; float w = a.worth - 2.6f * static_cast<float>(used[a.form]) - .45f * static_cast<float>(kinds[a.kind]); bool good = true; for (const Arch& b : o) { const float d = away(a.x - b.x, a.y - b.y); if (d < 80) { good = false; break; } if (!beside && d < gap) w -= 1.8f * (1 - d / gap); } if (!good || (beside && away(a.x - beside->x, a.y - beside->y) > 165)) continue; if (first) { const float d = away(a.x - ax, a.y - ay); w -= d > 420 ? std::min(2.5f, (d - 420) / 500) : 0; } if (w > most_) most_ = w, take = static_cast<int>(k); }
        if (take < 0 || most_ < .2f) return false; o.push_back(all[static_cast<size_t>(take)]); ++used[o.back().form]; ++kinds[o.back().kind]; return true; };
    const int near_ = many >= 4 ? 1 + (many >= 8) + (many >= 13) : 0; for (int k = 0; k < many - near_; ++k) if (!pick(nullptr, k == 0)) break; // and beside the finest ones stands a second, as the sea leaves them: a coast with one arch has more
    for (int k = 0, had = static_cast<int>(o.size()); k < had && static_cast<int>(o.size()) < std::min(many, had + near_); ++k) if (const Arch lead = o[static_cast<size_t>(k)]; lead.kind != 1) pick(&lead, false);
    for (Arch& a : o) { a.turn = 360 * (a.turn - static_cast<float>(down(a.turn))); } return o;
}
} // namespace land_maker
#if defined(_MSC_VER)
#pragma float_control(pop)
#endif
