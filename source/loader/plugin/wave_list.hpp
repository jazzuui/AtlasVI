// wave_list.hpp: the list of the waves that roll in on the beaches, as the game keeps it: one pointer (program start + 0x7C84630) to a set {id, waves, how many}, each wave 0x30 bytes with its points of 0x14 bytes.
// The game asks it for the nearest wave (sounds and the like). waves.bin is a list of one's own, made by AtlasVI's builder:
// "SHORE001", id, number of waves, number of points, the waves (at +8 the number of the first point instead of a pointer), the points.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace atlasvi {
class WaveList {
public:
    // true when the whole file fits together; the waves then point into our own memory
    bool read(const char* text, size_t size)
    {
        data_.clear(); set_ = {}; uint32_t head[3]{}; constexpr size_t kHead = 8 + sizeof head;
        if (size < kHead || std::memcmp(text, "SHORE001", 8) != 0) return false;
        std::memcpy(head, text + 8, sizeof head); const uint32_t waves = head[1], points = head[2];
        if (!waves || waves > 5000 || points > 200000 || size != kHead + size_t{waves} * 0x30 + size_t{points} * 0x14) return false;
        std::vector<uint64_t> d((size - kHead + 7) / 8); std::memcpy(d.data(), text + kHead, size - kHead); uint8_t* const first = reinterpret_cast<uint8_t*>(d.data()); uint8_t* const point = first + size_t{waves} * 0x30;
        for (uint32_t i = 0; i < waves; ++i) {
            uint8_t* const w = first + size_t{i} * 0x30; uint64_t from; uint16_t n; std::memcpy(&from, w + 8, 8); std::memcpy(&n, w + 0x10, 2);
            if (n < 2 || from + n > points) return false;
            for (uint32_t k = 0; k < n; ++k) { float v[5]; std::memcpy(v, point + (from + k) * 0x14, sizeof v); for (const float f : v) if (!(std::fabs(f) < 200000.f)) return false; }
            uint8_t* const at = point + from * 0x14; std::memcpy(w + 8, &at, 8); std::memcpy(w + 0x12, &n, 2); // as many places as points: nothing may grow in here
        }
        data_.swap(d); set_.id = head[0]; set_.waves = reinterpret_cast<uint8_t*>(data_.data()); set_.count = set_.room = static_cast<uint16_t>(waves); return true;
    }
    uint32_t count() const { return set_.count; }
    // lays our set into the game's pointer, or the game's own back; false = nothing to do, or somebody else changed it
    bool swap(void** pointer, bool ours)
    {
        if (ours) { if (!set_.count || !*pointer || *pointer == &set_) return false; theirs_ = *pointer; *pointer = &set_; return true; }
        if (!theirs_ || *pointer != &set_) return false;
        *pointer = theirs_; theirs_ = nullptr; return true;
    }
private:
    struct Set { uint32_t id = 0, spare = 0; uint8_t* waves = nullptr; uint16_t count = 0, room = 0; uint32_t spare2 = 0; } set_; static_assert(sizeof(Set) == 0x18);
    std::vector<uint64_t> data_; void* theirs_ = nullptr;
};
} // namespace atlasvi
