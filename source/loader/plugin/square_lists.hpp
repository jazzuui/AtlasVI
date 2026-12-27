// square_lists.hpp: the sea's pictures lie in grids of squares: how deep it is, its colour, the waves that roll in on the beaches. The game lists the squares of a grid once, while it reads the
// grid's settings at the start: for every number it asks whether it knows a picture of that name. Loose pictures with a number the game itself has none for are made known only when the
// world stands already, too late for that list: no new beach would have rolling waves, and the sea would have
// smooth shiny spots. So we let the game's own function make the list anew as soon as more pictures are known than the list holds.
// It is made in a copy of the grid and then laid in, its place first and its size last, never smaller than before: whoever reads meanwhile sees the old list or the new one. The old one is
// left in memory, because a grid that has not drawn yet still points into it.
#pragma once
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <vector>

namespace atlasvi {
struct GridGame { // what we need of the game
    uint64_t (*number)(uint32_t kind, const char* name); // the number a file is kept under, from its name (kind 2)
    bool (*known)(uint64_t number);                      // does it know a picture with that number
    void (*list)(void* grid);                            // makes the list of a grid
};
class SquareList {
public:
    static constexpr size_t kGrid = 0x280, kMap = 0x28;
    struct Map { void* places; uint32_t room, spare, used, flags; }; static_assert(sizeof(Map) == 24); // at +0x28 of a grid; the highest byte of the flags: it may grow
    static Map map(const uint8_t* grid) { Map m; std::memcpy(&m, grid + kMap, sizeof m); return m; }
    // how many of the grid's squares have a picture the game knows now
    uint32_t known(const uint8_t* grid, const GridGame& g)
    {
        const uint32_t across = one(grid, 0xF0), down = one(grid, 0xF4), size = one(grid, 0xFC); const uint32_t n = size ? (across / size) * (down / size) : 0;
        if (!n || n > 20000) return 0;
        if (grid != of_ || numbers_.size() != n) { // the names' numbers are worked out once
            char prefix[64]{}; const char* text = grid[0x87] & 0x80 ? reinterpret_cast<const char*>(grid + 0x78) : *reinterpret_cast<const char* const*>(grid + 0x78);
            if (!text || strncpy_s(prefix, text, 48) != 0 || !prefix[0]) return 0;
            numbers_.clear(); numbers_.reserve(n); char name[96];
            for (uint32_t i = 0; i < n; ++i) { (void)std::snprintf(name, sizeof name, "%s%u", prefix, i); numbers_.push_back(g.number(2, name)); }
            of_ = grid; tried_ = 0;
        }
        uint32_t have = 0; for (const uint64_t k : numbers_) have += g.known(k);
        return have;
    }
    // makes the list anew if the game knows more pictures than are on it; how many are on it then, 0: nothing was done
    uint32_t renew(uint8_t* grid, const GridGame& g)
    {
        const uint32_t have = known(grid, g); const Map now = map(grid);
        if (have <= now.used || have == tried_) return 0;
        tried_ = have; // once for each number of pictures: a list that stays shorter than that is not made over and over
        alignas(32) uint8_t copy[kGrid]; std::memcpy(copy, grid, sizeof copy); const Map none{nullptr, 0, 0, 0, now.flags}; std::memcpy(copy + kMap, &none, sizeof none);
        g.list(copy); const Map fresh = map(copy);
        if (!fresh.places || fresh.used <= now.used || fresh.room < now.room) return 0;
        *reinterpret_cast<void* volatile*>(grid + kMap) = fresh.places; *reinterpret_cast<volatile uint32_t*>(grid + kMap + 16) = fresh.used; *reinterpret_cast<volatile uint32_t*>(grid + kMap + 8) = fresh.room;
        return fresh.used;
    }

private:
    static uint32_t one(const uint8_t* grid, size_t where) { uint32_t v; std::memcpy(&v, grid + where, 4); return v; }
    const uint8_t* of_ = nullptr; std::vector<uint64_t> numbers_; uint32_t tried_ = 0;
};
} // namespace atlasvi
