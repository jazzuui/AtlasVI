// leavers.hpp: files leave the game's memory in the game's own moment for them.
// A frame of the game has a fixed order of work: it goes through the world and notes what is to be drawn, helpers draw that, then the game reads the marks "drawn in this picture", wipes them, and takes out what nobody needs,
// each kind of file at a moment of its own: the record of a file holds the number of that moment.
// On a fast PC the helpers are done by then. On a slow one, or when something else keeps the PC busy, they still draw, and a list of placed things that goes now takes away what they have not come to yet: the game stops.
// Until 1.2.4 that happened now and then in the middle of a Save, about once in a hundred. Models have their marks, but those were wiped already when the Loader asked for them.
// Now whoever wants a file out only says so. When its moment comes, the Loader waits until this picture is drawn, and then it goes. The next picture is only noted down afterwards.
#pragma once
#include <algorithm>
#include <cstdint>
#include <vector>
namespace atlasvi {
struct LeaverGame {
    bool (*used)(uint32_t kind, uint32_t slot);                                     // held by something, or drawn in this picture (a list: only held): right only while the marks are there
    bool (*wanted)(uint32_t kind, uint32_t slot);                                   // lists and solids: on the stage again
    bool (*take)(uint32_t kind, uint32_t slot);                                     // out of memory, if nothing holds it. True: it has gone
    bool (*quiet)();                                                                // waits until this picture is drawn. False: that takes too long, not now
};
class Leavers {
public:
    static constexpr uint32_t kMoments = 32, kDrawn = 0;                            // the moment of what is drawn from: there the marks are wiped already, so they are read before
    void add(uint32_t moment, uint32_t kind, uint32_t slot)
    {
        if (moment >= kMoments) return; std::vector<One>& l = all_[moment];
        if (std::none_of(l.begin(), l.end(), [&](const One& o) { return o.kind == kind && o.slot == slot; })) l.push_back({kind, slot, false});
    }
    bool any(uint32_t moment) const { return moment < kMoments && !all_[moment].empty(); }
    void look(const LeaverGame& g) { for (One& o : all_[kDrawn]) o.free = !g.used(o.kind, o.slot); } // the marks of this picture are complete, and nobody has wiped them yet
    uint32_t come(uint32_t moment, const LeaverGame& g)                             // the moment is there: how many went. What cannot go is forgotten: whoever wants it out asks again
    {
        if (!any(moment) || !g.quiet()) return 0; std::vector<One> l; l.swap(all_[moment]); uint32_t n = 0;
        // The far trees of a list show from the next picture on after the near ones have gone. So a parent goes in the same moment as its children: round again until none leaves any more. (Before 1.2.3 the far trees stayed
        // until nobody looked at them, and trees that were taken away stood there again.)
        for (bool went = true; went;) {
            went = false;
            for (size_t i = 0; i < l.size();) {
                if ((moment != kDrawn || l[i].free) && !g.wanted(l[i].kind, l[i].slot) && g.take(l[i].kind, l[i].slot)) { l[i] = l.back(); l.pop_back(); went = true; ++n; } else ++i;
            }
        }
        return n;
    }
private:
    struct One { uint32_t kind, slot; bool free; };
    std::vector<One> all_[kMoments];
};
}
