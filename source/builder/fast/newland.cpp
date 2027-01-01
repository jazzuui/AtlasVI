// newland.cpp: the part of fast.dll that makes land for a new map. The launcher calls it for the preview and for the finished plan, tests call it from Python.
// A wish is six whole numbers: seed, style (0 to 7), size (0 small, 1 medium, 2 large), and three sliders from 0 to 100: how mountainous, how ragged the coast, how much forest.
#include "land_plan.hpp"

namespace
{
land_maker::Wish wished(const int* w) { land_maker::Wish o; o.seed = static_cast<uint32_t>(w[0]); o.style = w[1]; o.size = w[2]; o.high = static_cast<float>(w[3]) / 100; o.ragged = static_cast<float>(w[4]) / 100; o.wood = static_cast<float>(w[5]) / 100; return o; }
int cores() { return std::clamp(static_cast<int>(std::thread::hardware_concurrency()) / 2, 1, 6); }
}
extern "C" __declspec(dllexport) const char* newland_style(int i) { return i >= 0 && i < land_maker::Styles ? land_maker::kStyle[i] : nullptr; } // the names of the styles, null behind the last one
extern "C" __declspec(dllexport) int newland_fits(int size, int w, int h) { return land_maker::fits(size, w, h); } // has a map so wide and high (metres) room for a land of this size?
// The land from above: wide x high dots, four bytes each (blue, green, red, 255 on land and in the shallows and 0 where nothing but deep sea is), the top row first. round: how much one sees, 1 is just the land, 1.16 is usual, 8 shows it small in the middle of a large map. facts: the highest top in metres, square kilometres of land, how much of it is flat (0 to 1)
extern "C" __declspec(dllexport) int newland_preview(const int* wish, int wide, int high, float round, uint8_t* bgra, float* facts)
{
    if (!wish || !bgra || wide < 16 || high < 16 || wide > 4096 || high > 4096) return 1;
    try { const land_maker::Facts f = land_maker::preview(wished(wish), wide, high, bgra, cores(), std::clamp(round, .5f, 60.f)); if (facts) facts[0] = f.top, facts[1] = f.area, facts[2] = f.flat; return 0; } catch (...) { return 2; }
}
// The finished land as a plan in a folder without one. map: west, south, width, height of the area for building, and where one arrives (x, y), in metres. brushes: Building Kit\Assets\Plants\Brushes.txt, or null for a land without trees.
// tell(hundredths): may be null; gives back something else than 0 to stop. facts, 12 numbers: top, square kilometres, flat, steepest, kilometres of coast, how much of it is beach, lakes, trees, plants, and where one arrives: x, y, z.
// Gives back 0: done, 1: stopped, 2: the map is too small, 3: it could not be written, 4: there is a plan in that folder already, 5: something else
extern "C" __declspec(dllexport) int newland_plan(const int* wish, const int* map, const wchar_t* folder, const wchar_t* brushes, int (*tell)(int), float* facts)
{
    if (!wish || !map || !folder) return 5;
    try {
        using namespace land_maker; std::atomic<bool> stop{false}; const auto say = [&](int k) { if (tell && tell(k)) stop = true; return stop.load(); }; const Where m{map[0], map[1], map[2], map[3], map[4], map[5]}; const Wish w = wished(wish); if (!fits(w.size, m.w, m.h)) return TooSmall; if (say(2)) return Stopped;
        const Land l = make(w, cores(), &stop); if (say(45)) return Stopped; Put p; const Answer a = put(l, m, folder, brushes ? std::filesystem::path(brushes) : std::filesystem::path(), cores(), &stop, &p); if (a != Good) return a; say(100);
        if (facts) { const float f[12] = {l.top, l.area, l.flat, l.steepest, l.coast, l.beach, static_cast<float>(l.lakes.size()), static_cast<float>(p.trees), static_cast<float>(p.plants), static_cast<float>(p.mx + p.ax), static_cast<float>(p.my + p.ay), p.az}; std::copy(f, f + 12, facts); } return Good;
    } catch (...) { return 5; }
}
