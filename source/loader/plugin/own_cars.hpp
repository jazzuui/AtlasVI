#pragma once
// The cars a save remembers, parked somewhere in the old land, have icons on the big map. Far away such an icon stands at a fixed place (those are put away with all the others), but near it hangs
// on the car itself, and on another map that would be in a hill or in the sea. So it shows there only once the player has been right beside the car since they came over: the car they drive
// and park shows, the old ones do not.
#include <cmath>
#include <cstdint>

class OwnCars {
public:
    // Every tick: where the player is. The first jump of more than 300 m at once is the way over: what was beside them before counts no more. Later jumps (a menu's) change nothing.
    void player(float x, float y, float z)
    {
        if (known_ && !over_ && std::hypot(x - me_.x, y - me_.y) > kJump)
            over_ = true, count_ = 0;
        me_ = {x, y, z}, known_ = true;
    }
    // The game ends or starts over.
    void forget() { count_ = 0, known_ = over_ = false; }
    // A car with an icon stands there: may the icon show?
    bool shows(float x, float y, float z)
    {
        const Spot car{x, y, z};
        const bool beside = known_ && apart(car, me_) < kBeside && std::fabs(z - me_.z) < kLevel;
        const uint32_t have = count_ < kMost ? count_ : kMost;
        uint32_t nearest = have;
        float least = kSame;
        for (uint32_t i = 0; i < have; ++i)
            if (const float d = apart(car, spots_[i]); d < least)
                least = d, nearest = i;
        if (beside) // the place goes along with a car that is driven
            spots_[nearest < have ? nearest : count_++ % kMost] = car;
        return beside || nearest < have;
    }

private:
    struct Spot { float x, y, z; };
    static float apart(const Spot& a, const Spot& b) { return std::hypot(a.x - b.x, a.y - b.y, a.z - b.z); }
    static constexpr uint32_t kMost = 64;
    // Metres. kLevel: the save's cars may stand deep inside a new hill, whoever walks over them is not beside them. kSame: a car does not get 8 m further in one tick.
    static constexpr float kJump = 300.f, kBeside = 25.f, kLevel = 4.f, kSame = 8.f;
    Spot me_{}, spots_[kMost]{};
    uint32_t count_ = 0;
    bool known_ = false, over_ = false;
};
