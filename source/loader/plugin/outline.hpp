#pragma once
// An area of the old land that stays as it was on another map: a closed line of corners, one a line in the list ("A <x> <y>", in order).
// What the old land brings by itself (its parked vehicles) stays inside of it and nowhere else. No line: nowhere.
#include <cstddef>
#include <vector>

namespace atlasvi {
class Outline {
public:
    void add(float x, float y) { corners_.push_back({x, y}); }
    size_t size() const noexcept { return corners_.size(); }
    bool holds(float x, float y) const noexcept // even and odd: how many sides lie east of the point
    {
        if (corners_.size() < 3)
            return false;
        bool in = false;
        for (size_t i = 0, j = corners_.size() - 1; i < corners_.size(); j = i++) {
            const Corner &a = corners_[i], &b = corners_[j];
            if ((a.y > y) != (b.y > y) && x < (b.x - a.x) * (y - a.y) / (b.y - a.y) + a.x)
                in = !in;
        }
        return in;
    }

private:
    struct Corner { float x, y; };
    std::vector<Corner> corners_;
};
} // namespace atlasvi
