// The game's list of loose files: a number for each, 65,535 at most in one run of the game. A big map begins with most of them, and every changed file of a Build takes another one.
// So the numbers are used again: what one Build put into the game and a later one has replaced, nobody asks for any more. The new file's entry (the last of the list) moves into such a place.
//   reader + 0x25A8: 64 blocks of 1,024 entries of 0x30 bytes {32 bytes about the file, its path, a byte} | + 0x27A8 how many | + 0x27B0 places in the table path -> number | + 0x27B8 the table {path, u16 number}
//   reader + 0x18 / + 0x20: the list of open files {handle (-1: free), u32 number, .., device}
#pragma once
#include <cstdint>
#include <cstring>
#include <vector>
namespace atlasvi {
class LooseBook {
public:
    static constexpr uint32_t kMost = 65535 - 16;                                   // a few stay for the game itself
    static uint32_t used(const uint8_t* reader) { return get<uint32_t>(reader, 0x27A8); }
    static bool open(const uint8_t* reader, uint32_t number)
    {
        const uint8_t* const list = get<const uint8_t*>(reader, 0x20); const uint32_t room = get<uint32_t>(reader, 0x18); if (!list || room > 65536) return true;
        for (uint32_t i = 0; i < room; ++i) if (get<int64_t>(list, 24ull * i) != -1 && get<uint32_t>(list, 24ull * i + 8) == number) return true;
        return false;
    }
    // The last entry takes the place `into`, and the list gets one shorter. False: nothing was changed.
    static bool move_last(uint8_t* reader, uint32_t into)
    {
        const uint32_t n = used(reader), last = n - 1; uint8_t* const table = get<uint8_t*>(reader, 0x27B8); const uint32_t places = get<uint32_t>(reader, 0x27B0);
        if (!n || n > 65536 || into >= last || !table || !places || places > 1u << 20 || (places & (places - 1))) return false;
        uint8_t* const from = entry(reader, last), * const to = entry(reader, into); if (!from || !to) return false;
        uint8_t* name = nullptr;                                                    // the path that leads to the last number
        for (uint32_t i = 0; i < places && !name; ++i) if (uint8_t* const e = table + 16ull * i; get<uint64_t>(e, 0) && get<uint16_t>(e, 8) == last) name = e;
        if (!name) return false;
        std::memcpy(to, from, 0x30); const uint16_t k = static_cast<uint16_t>(into); std::memcpy(name + 8, &k, 2); std::memcpy(reader + 0x27A8, &last, 4); return true;
    }
    void mine(uint32_t number) { if (mine_.empty()) mine_.assign(65536, false); if (number < 65536) mine_[number] = true; }
    void replaced(uint32_t number) { if (number < 65536 && !mine_.empty() && mine_[number]) { mine_[number] = false; free_.push_back(number); } }  // only what an exchange brought: the world's own files may be asked for by their paths again
    size_t free() const { return free_.size(); }
    uint32_t room(const uint8_t* reader) const { const uint32_t n = used(reader); return (n < kMost ? kMost - n : 0) + static_cast<uint32_t>(free_.size()); }
    // `fresh` was just added to the list; -> the number to go on with
    uint32_t settle(uint8_t* reader, uint32_t fresh)
    {
        if (fresh + 1 == used(reader)) for (size_t i = free_.size(); i--;) if (const uint32_t to = free_[i]; !open(reader, to) && move_last(reader, to)) { free_.erase(free_.begin() + static_cast<ptrdiff_t>(i)); fresh = to; break; }
        mine(fresh); return fresh;
    }

private:
    std::vector<uint32_t> free_; std::vector<bool> mine_;
    template <class T> static T get(const uint8_t* p, size_t at) { T v; std::memcpy(&v, p + at, sizeof v); return v; }
    static uint8_t* entry(uint8_t* reader, uint32_t n) { uint8_t* const block = get<uint8_t*>(reader, 0x25A8 + 8ull * (n >> 10)); return block ? block + 0x30ull * (n & 1023) : nullptr; }
};
}
