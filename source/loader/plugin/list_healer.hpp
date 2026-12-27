// A placement list can stand on the stage without a type list it needs (the colder the start, the more of them; then houses or whole far hills are missing).
// The game threw the type list away while the list stayed in memory, and taking the list off the stage and back is not enough: it comes back out of memory without asking for the type list. So here such a list
// is taken off the stage, really thrown out of memory and only then wanted again; read anew it brings its type lists along. If that does not help twice, the type lists are asked for by name.
#pragma once
#include <cstdint>
namespace atlasvi {
struct ListGame {                                   // what the healer needs from the game
    int (*broken)(uint32_t* out, int room);         // lists on the stage that miss a type list
    bool (*on_stage)(uint32_t slot);
    bool (*in_memory)(uint32_t slot);
    void (*drop)(uint32_t slot);                    // out of memory, if nothing holds it
    float (*reach)(uint32_t slot, const float* set);// how near the viewer must be for the list to be wanted; below nothing: never
    void (*bring)(uint32_t slot);                   // asks for its missing type lists directly
};
class ListHealer {
public:
    static constexpr int kRoom = 64, kPatience = 5, kTurns = 40, kTries = 3, kForget = 120; // looks in a row before a list counts as broken (one that is just being read is not), looks until it must be gone, tries for each list
    struct News { uint32_t begun = 0, healed = 0, stuck = 0, given_up = 0, last = 0; bool quiet = true; };
    // one look, every half second; tell(slot) is called when a list is taken in hand
    template <class Tell> News look(const ListGame& g, Tell&& tell)
    {
        News n;
        for (int i = 0; i < busy_n_;) {
            Busy& b = busy_[i];
            if (!g.on_stage(b.slot) && g.in_memory(b.slot)) g.drop(b.slot);
            const bool gone = !g.on_stage(b.slot) && !g.in_memory(b.slot);
            if (!gone && ++b.turns < kTurns) { ++i; continue; }
            (void)g.reach(b.slot, &b.reach); n.last = b.slot; if (gone) ++n.healed; else { ++n.stuck; if (Seen* s = find(b.slot)) s->tries = kTries + 1; } // something holds it: left alone from now on
            b = busy_[--busy_n_];
        }
        uint32_t now[kRoom]; const int c = g.broken(now, kRoom);
        for (int i = 0; i < seen_n_;) { // one that is well again; after a minute it is forgotten, so that a later loss counts anew
            Seen& s = seen_[i];
            if (has(now, c, s.slot) || hand(s.slot)) s.well = 0; else { s.looks = 0; if (++s.well > kForget) { s = seen_[--seen_n_]; continue; } }
            ++i;
        }
        for (int i = 0; i < c; ++i) {
            if (hand(now[i])) continue;
            Seen* s = find(now[i]);
            if (!s) { if (seen_n_ == kSeen) continue; seen_[seen_n_] = {now[i], 0, 0, 0}; s = &seen_[seen_n_++]; }
            if (s->tries > kTries || ++s->looks < kPatience || busy_n_ == kRoom) continue;
            const float r = g.reach(now[i], nullptr); if (!(r > 0.0f)) continue; // not wanted any more anyway
            s->looks = 0; if (++s->tries > kTries) { ++n.given_up; n.last = now[i]; continue; }
            tell(now[i]); if (s->tries == kTries) g.bring(now[i]);
            busy_[busy_n_++] = {now[i], r, 0}; const float never = -1.0f; (void)g.reach(now[i], &never); ++n.begun;
        }
        n.quiet = busy_n_ == 0; return n;
    }
    int in_hand() const { return busy_n_; }
private:
    static constexpr int kSeen = 512;
    struct Busy { uint32_t slot; float reach; int turns; }; struct Seen { uint32_t slot; int looks, tries, well; };
    Busy busy_[kRoom]{}; Seen seen_[kSeen]{}; int busy_n_ = 0, seen_n_ = 0;
    static bool has(const uint32_t* l, int n, uint32_t v) { for (int i = 0; i < n; ++i) if (l[i] == v) return true; return false; }
    bool hand(uint32_t v) const { for (int i = 0; i < busy_n_; ++i) if (busy_[i].slot == v) return true; return false; }
    Seen* find(uint32_t v) { for (int i = 0; i < seen_n_; ++i) if (seen_[i].slot == v) return &seen_[i]; return nullptr; }
};
}
