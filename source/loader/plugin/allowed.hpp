#pragma once
// Where vehicles may be on a map of one's own: traffic is allowed on roads drawn in with AtlasVI, and vehicles on the things it placed.
// The file `vehicles.txt` lies beside the world's `heights.txt`, so a copy of a world reads its own. One place a line, metres, x east, y north, z up; '#' starts a remark:
//   road x y z half                        a point of a built road, at most 10 m from the next one; half = half the road's width
//   box x y z half_x half_y height turn    a placed thing: the middle of its foot, half its size before turning, its height, turn in degrees counter-clockwise
// No file, or an empty one: no place is allowed.
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <string_view>
#include <unordered_map>
#include <vector>

class Allowed {
public:
    // Reads the whole text; returns how many lines were not understood.
    uint32_t read(std::string_view text)
    {
        roads_.clear(), boxes_.clear(), cells_.clear();
        uint32_t bad = 0;
        while (!text.empty()) {
            const size_t end = text.find('\n');
            std::string_view line = text.substr(0, end);
            text = end == text.npos ? std::string_view{} : text.substr(end + 1);
            line = line.substr(0, line.find('#'));
            const std::string_view kind = word(line);
            if (kind.empty())
                continue;
            float v[7]{};
            if (kind == "road" && numbers(line, v, 4) && v[3] > 0 && v[3] <= 100) {
                const uint32_t n = static_cast<uint32_t>(roads_.size());
                roads_.push_back({v[0], v[1], v[2], v[3] + kBeside});
                put(v[0], v[1], v[3] + kBeside, n);
            } else if (kind == "box" && numbers(line, v, 7) && v[3] > 0 && v[4] > 0 && v[3] <= 1000 && v[4] <= 1000 && v[5] >= 0) {
                const uint32_t n = static_cast<uint32_t>(boxes_.size());
                const float a = v[6] * 0.017453293f;
                boxes_.push_back({v[0], v[1], v[2], v[3] + kRound, v[4] + kRound, v[5], std::cos(a), std::sin(a)});
                put(v[0], v[1], std::sqrt((v[3] + kRound) * (v[3] + kRound) + (v[4] + kRound) * (v[4] + kRound)), n | kBox);
            } else {
                ++bad;
            }
        }
        return bad;
    }
    bool at(float x, float y, float z) const
    {
        if (cells_.empty())
            return false;
        const auto cell = cells_.find(key(index(x), index(y)));
        if (cell == cells_.end())
            return false;
        for (const uint32_t i : cell->second) {
            if (i & kBox) {
                const Box& b = boxes_[i & ~kBox];
                const float dx = x - b.x, dy = y - b.y;
                if (std::fabs(dx * b.c + dy * b.s) <= b.hx && std::fabs(dy * b.c - dx * b.s) <= b.hy && z >= b.z - kUnder && z <= b.z + b.height + kOver)
                    return true;
            } else {
                const Road& r = roads_[i];
                if ((x - r.x) * (x - r.x) + (y - r.y) * (y - r.y) <= r.reach * r.reach && z >= r.z - kUnder && z <= r.z + kOver)
                    return true;
            }
        }
        return false;
    }
    size_t roads() const { return roads_.size(); }
    size_t boxes() const { return boxes_.size(); }

private:
    struct Road { float x, y, z, reach; };
    struct Box { float x, y, z, hx, hy, height, c, s; };
    // beside a road (points lie up to 10 m apart), round a thing, below and above the surface
    static constexpr float kBeside = 6, kRound = 2, kUnder = 3, kOver = 5, kCell = 64;
    static constexpr uint32_t kBox = 0x80000000;
    static int32_t index(float v) { return static_cast<int32_t>(std::floor(std::clamp(v, -200000.0f, 200000.0f) / kCell)); }
    static uint64_t key(int32_t x, int32_t y) { return static_cast<uint64_t>(static_cast<uint32_t>(x)) << 32 | static_cast<uint32_t>(y); }
    void put(float x, float y, float reach, uint32_t what)
    {
        for (int32_t j = index(y - reach); j <= index(y + reach); ++j)
            for (int32_t i = index(x - reach); i <= index(x + reach); ++i)
                cells_[key(i, j)].push_back(what);
    }
    static std::string_view word(std::string_view& s)
    {
        const size_t a = s.find_first_not_of(" \t\r");
        if (a == s.npos)
            return s = {};
        const size_t b = std::min(s.find_first_of(" \t\r", a), s.size());
        const std::string_view w = s.substr(a, b - a);
        s = s.substr(b);
        return w;
    }
    static bool numbers(std::string_view s, float* v, int n)
    {
        for (int i = 0; i < n; ++i) {
            const std::string_view w = word(s);
            if (w.empty() || w.find_first_not_of("+-.0123456789eE") != w.npos)
                return false;
            const auto got = std::from_chars(w.data(), w.data() + w.size(), v[i]);
            if (got.ec != std::errc{} || got.ptr != w.data() + w.size() || v[i] > 200000 || v[i] < -200000)
                return false;
        }
        return word(s).empty();
    }
    std::vector<Road> roads_;
    std::vector<Box> boxes_;
    std::unordered_map<uint64_t, std::vector<uint32_t>> cells_;
};
