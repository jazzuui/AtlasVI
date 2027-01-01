#pragma once
// The cars of the save, on a map of one's own.
// 1. While the map loads, the game puts the save's cars where they stood in the old land: here that is open sea, they sink, and it says "destroyed". Such an order is let fail, in the game's
//    own way (as if its place lay outside the world), so nothing comes into being. The game asks again and again: an order for the same place stays refused.
// 2. A car that is called later (the phone's list): the game makes it right under the player, where it waits, searches a place on a road for it (ten times, a little wider each time) and sets it there.
//    It waits 21 m under the level of the sea, however high the player stands (seen at 2, 8, 9, 20 and 26 m): not a fixed way under them, as it was read at first.
//    Without a road it says "Sorry" and takes the car back. So its search hears of one place: flat, dry, free ground beside the player. Not the first search: that one wants a place out of sight.
//    It counts as brought only when it stands within 10 m of the place found; until then nobody may move it.
// 3. With no dry, flat ground near the player (far out at sea) the search finds nothing, as the game knows it, and AtlasVI is asked once per call to show the reason (event "atlasvi:say").
// 4. The called cars are known by number and name: "clearair:cars" lists them after every change and on "clearair:list"; "clearair:hide" {"id":1,"hidden":true} takes one (id 0: all) out of
//    the way of somebody who builds: not seen, not solid, held still.
// 5. The phone's app lets a car be called only inside one big area of the old land. When it asks for that area on a map of one's own it hears that there is none: then every place is allowed.
// 6. A rider on a scooter brings the car. Whether they are seen is a setting of the map ("clearair:scooter" {"on":true}). Not seen: they are taken out of sight and hearing, the game's own
//    program goes on with them and sends them away as always.
//    A brought car the player has left far behind is put away by the game and made again when they come back: where it stood is remembered, so that order passes and it keeps its number here,
//    whatever number the game asks under then (it asked for both cars under the same one). Two that stood side by side may come back at once.
//    Its place is on the map all the time, also from far away: with a mark of our own. The game's icons for an own car are switched off in the icon book of an empty map, together with those
//    of the old land; a mark of the player's own kind with the picture of a car is not. The latest car is blue, the earlier one grey. Two at most: the game lets each character have one car
//    out and puts the earlier one back into the garage itself.
// 7. The free calls never run out: the game counts them per day, and when it asks how long ago the last counted day was it hears "a day" at least. No money is touched.
// 8. Two estates and one area of the old land have a place of their own for a called car: who stands in one of them (on a map of one's own that is just a piece of land) gets the search
//    around that far place, or the car at one of four fixed parking places. So while a car is called the game hears that the player is at none of their estates; and a search around one
//    of those places, or around the player at another height, is answered like any other of the call.
// 9. VISE's own menu orders its cars with the very call the game's programs use for stored cars (seen 2026-12-31: every car of the menu was refused here). So the call itself is listened to as well,
//    and who made it decides: a mod reaches it by VISE's way for natives, the game's programs do not. That way back is learned by asking once ourselves; the game never hears of that question.
//    Should it stay unknown, the place decides: beside the player and at their height, where nothing was refused before, is a mod's car.
// 10. While a Save's new land goes into the running game there is no solid ground for about two seconds (events "atlasvi:swap" and "atlasvi:swapped"): every car is held still in that time, and
//    let go when the ground answers again, on top of it if it is higher now. One that was driving goes on as fast as before. The game's own question for the ground knows the land alone, no
//    road, bridge or floor: in a tunnel it finds nothing under a car, only the hill over it. So a car that has something solid right under it is let go where it stands.
// Traffic, townsfolk and cars made by scripts of ours go other ways. Nothing is written into the save.
#include <windows.h>
#include <intrin.h>
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <string>
#include <string_view>
#include <initializer_list>
#include "vise.h"
#include "hook.hpp"

namespace own_car {
struct V3 { float x, y, z; };
struct alignas(16) Handle { uint64_t a = 0, b = 0; bool operator==(const Handle& o) const { return a == o.a && b == o.b; } explicit operator bool() const { return a != 0; } };
struct Car { Handle h; V3 at; };

constexpr uint64_t kOrder = 0x04AB82C0, kPool = 0x0ABBE8C8, kHandleFor = 0x002A6520; // version 1.0.2.1 of the game
constexpr uint8_t kOrderStart[] = {0x41, 0x56, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0xB0, 0x08, 0x00, 0x00};
constexpr uint64_t kMake = 0x04A80260; // VEHICLE::_CREATE_VEHICLE_FROM_SETUP_ASYNC: what programs and mods call; it goes on to kOrder
constexpr uint8_t kMakeStart[] = {0x56, 0x57, 0x48, 0x81, 0xEC, 0x88, 0x00, 0x00, 0x00, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
constexpr uint64_t kArea = 0x03C19880; // MISC::_GET_SCRIPT_AREA_FROM_NAME_HASH
constexpr uint8_t kAreaStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
constexpr uint32_t kDeliveries = 0xCCF31A70; // the area where a car may be delivered; only the app asks for it
constexpr uint64_t kSearch = 0x015A8D30, kFound = 0x01899D90, kSearchOf = 0x01549DA0; // a search for places on roads: begin it, hand its places over, its record by number
constexpr uint8_t kSearchStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x81, 0xEC, 0x48, 0x01, 0x00, 0x00};
constexpr uint8_t kFoundStart[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x20};
constexpr uint64_t kSince = 0x03CD16F0, kUnlocked = 0x044CB870, kVolumes = 0x04A81AE0; // natives: difference of two times, is something unlocked, the volumes at a place
constexpr uint8_t kSinceStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0x83, 0x79, 0x10, 0x00, 0x48, 0x89, 0xCE};
constexpr uint32_t kMark = 0x85C4987B, kCarPicture = 0x682549AA, kOnCar = 0xEA2BE367; // BLIP_STYLE_WAYPOINT, blip_car, and the name under which the game itself hangs a mark on a car (without one it makes none)
constexpr uint32_t kBlue = 0x2799C363, kGrey = 0xA095ABAB, kGreyLook = 0x4BDC0561; // the colour of the marker, that of the plain base, and the modifier of the icon book that gives the second one
constexpr uint64_t kEstates = 0x0445DCA0;   // MISC::_GET_CURRENT_OWNED_ESTATES: a list, or 0 for none; begins like kArea
constexpr uint32_t kMoreCalls = 0x01BAD7D5; // what gives five free calls a day in place of three: asked right after the time since the last counted day
constexpr uint32_t kScooter = 0x3C513F9A;    // the lower half of the scooter's model number: so it stands in its order
constexpr float kBeside = 25.f;     // one that stands this near on the ground is left where it is
constexpr float kDeep = -15.f;      // a called car waits lower than this (at -21); no car a save has parked stands that deep under the sea
constexpr double kSettled = 8.0;    // seconds of clear picture and a living player until calls count
constexpr double kPatience = 30.0;  // seconds an accepted car may take to come
constexpr double kBring = 120.0;    // and until it stands at its place: the game searches up to ten times
constexpr uint32_t kLandAndThings = 1 | 16; // what a ray looks for
constexpr uint32_t kMost = 512, kPlaces = 32, kCalled = 16, kTried = 12;
// where the game searches in place of the player's surroundings: the two estates' places, and that of the script area 8535A1E3
constexpr float kOldCentres[3][3] = {{1971.1f, 1549.5f, 3.5f}, {-48.528f, -941.677f, 9.514f}, {-2889.6f, 4597.5f, 24.1f}};
struct Called { Handle h; V3 last{}; int tries = 0; uint32_t id = 0, number = 0; bool hidden = false; char name[48]{}; double waits = 0.0; uint32_t mark = 0, words = 0, turn = 0, colour = 0; };

struct State {
    const vise_host_api_v1* host = nullptr;
    uint64_t base = 0, me = 0, coords = 0, dead = 0, black = 0, heading = 0, ground = 0, water = 0, taken = 0, put = 0, settle = 0, inside = 0, model = 0, title = 0, words = 0, seen = 0, solid = 0, hold = 0, driver = 0, hush = 0, mark_on = 0, mark_at = 0, mark_there = 0, mark_off = 0, mark_look = 0, mark_name = 0, mark_colour = 0, mark_more = 0, mark_less = 0;
    vise_handle_t hook{}, area_hook{}, make_hook{}, more_hooks[6]{}, on_list{}, on_hide{}, on_scooter{}, on_swap{}, on_swapped{};
    uint64_t (*make)(void*) = nullptr; uint64_t make_name = 0, speed = 0, set_speed = 0, ray = 0, ray_said = 0; bool making = false, learned = false, swaps = false, swapped = false; int learn_tries = 0; // the call that makes a car
    uint64_t (*area)(void*) = nullptr;
    uint32_t (*search_new)(const uint8_t*) = nullptr;
    uint64_t (*found)(uint32_t, void*) = nullptr;
    uint8_t* (*search_of)(uint32_t) = nullptr;
    uint64_t (*since)(void*) = nullptr;
    uint64_t (*unlocked)(void*) = nullptr;
    uint64_t (*volumes)(void*) = nullptr;
    uint64_t (*estates)(void*) = nullptr;
    uint32_t more = 0;              // which of the six are in place
    bool hooked = false, everywhere = false, listing = false, hiding = false, riding = false;
    uint64_t (*order)(void*, uint64_t, uint64_t, uint64_t) = nullptr;
    SRWLOCK lock = SRWLOCK_INIT;
    // under the lock: written by the game's programs and by the tick
    V3 player{}, places[kPlaces]{};
    uint32_t place_count = 0, refused = 0;
    bool known = false;
    double clear = 0.0, wait = 0.0;
    bool dry = false, tell = false; // is there ground for a car; a call was made without
    V3 spot{};                      // the good place beside the player
    double bring = 0.0;             // a call goes on: how much longer the search for its place is answered
    uint32_t round = 0, search = 0; // the searches of this call; the number of the one that gets our answer
    bool searching = false, answered = false, next_spot = false;
    V3 tried[kTried]{}, answer{};   // the places given so far in this call, and the last of them
    uint32_t tried_count = 0;
    uint32_t passed = 0, bare = 0, held = 0; // of this call: searches that went by, searches without ground for a car, lists of estates held back
    bool groundless = false;        // the player was told that there is no ground
    double ride = 0.0;              // the scooter was ordered: how long it may still take to come
    Handle ride_before[kMost]{};
    uint32_t ride_count = 0;
    bool scooter = true;            // is the rider seen
    struct Wish { uint32_t id; bool hidden; } wishes[16]{}; // asked for from outside
    uint32_t wish_count = 0;
    bool list_asked = false;
    V3 wanted{};                    // where the car is made
    uint32_t wanted_number = 0;     // which of the save's cars it is
    struct Left { uint32_t number = 0, id = 0; bool hidden = false; V3 at{}; char name[48]{}; uint32_t mark = 0, words = 0, turn = 0, colour = 0; double back = 0.0; } left[kCalled]{}; // brought cars that are put away for now; back: the game makes it again, how long that may still take
    Handle before[kMost]{};
    uint32_t before_count = 0;
    Handle back_before[kMost]{};    // what was there before the first of those that come back
    uint32_t back_count = 0;
    struct Line { char text[200]; } lines[8]{};
    uint32_t line_count = 0;
    // the tick alone
    Called called[kCalled]{};
    uint32_t next_id = 1, turns = 0; // turns: counts the cars that came, the highest is the latest
    bool changed = false;
    ULONGLONG said = 0;
    Handle rider{};                 // the scooter of this delivery
    struct Held { Handle h; V3 at{}; uint64_t way[2]{}; } held_cars[kMost]{}; // held still while there is no ground
    uint32_t held_count = 0;
    bool holding = false;
    double hold_left = 0.0;
    bool rider_away = false;
};
inline State g;
inline std::atomic<bool> g_active{false};
inline std::atomic<int> g_ground{0};               // 0: it is there, 1: a Save's new land goes in, 2: it is said to be back
inline std::atomic<void*> g_mod_way{nullptr};      // where a mod's call of a native goes back to
inline std::atomic<uint32_t> g_mod_cars{0};        // cars that mods ordered
inline thread_local bool t_learning = false, t_by_mod = false;

inline float flat(const V3& a, const V3& b) { return std::hypot(a.x - b.x, a.y - b.y); }
// Is this where the game lets a called car wait: right under the player, and deep under the sea whatever their height, or (as it was read at first) 12 to 45 m under them.
inline bool waits_under(const V3& p, const V3& player, float reach) { return flat(p, player) < reach && p.z < player.z - 12.f && (p.z > player.z - 45.f || p.z < kDeep); }
inline uint64_t two(float a, float b) { uint32_t u[2]; std::memcpy(u, &a, 4); std::memcpy(u + 1, &b, 4); return u[0] | static_cast<uint64_t>(u[1]) << 32; }
inline uint64_t one(float a) { return two(a, 0.f); }
inline void line(const char* t) { g.host->log(g.host->ctx, VISE_LOG_INFO, {t, std::strlen(t)}); }

inline bool ask(uint64_t name, std::initializer_list<uint64_t> args, vise_native_ctx_v1& c)
{
    c = {}; c.size = sizeof c;
    if (!name) return false;
    for (const uint64_t a : args) c.args[c.arg_count++] = a;
    return g.host->invoke_native(g.host->ctx, name, &c) == VISE_OK;
}
inline bool yes(uint64_t name, std::initializer_list<uint64_t> args, bool otherwise)
{
    vise_native_ctx_v1 c;
    return ask(name, args, c) && c.return_count ? (c.returns[0] & 0xFFFFFFFF) != 0 : otherwise;
}

// every vehicle there is, with its place
#ifdef OWN_CAR_TEST
uint8_t* test_record(uint32_t id);
uint32_t cars(Car* out, uint32_t room);
#else
inline uint32_t cars(Car* out, uint32_t room)
{
    uint32_t n = 0;
    __try {
        const uint8_t* const pool = *reinterpret_cast<const uint8_t* const*>(g.base + kPool);
        if (!pool) return 0;
        uint8_t* store; const uint32_t* marks; uint32_t step, cap, full;
        std::memcpy(&store, pool, 8); std::memcpy(&step, pool + 8, 4); std::memcpy(&cap, pool + 12, 4); std::memcpy(&marks, pool + 0x28, 8); std::memcpy(&full, pool + 0x30, 4);
        if (!store || !marks || cap > 65536) return 0;
        for (uint32_t i = 0; i < cap && n < room; ++i) {
            if (full & ~marks[i]) continue;
            uint8_t* const car = store + static_cast<size_t>(step) * i;
            const uint8_t* body; std::memcpy(&body, car + 0x80, 8);
            if (!body) continue;
            Handle h; reinterpret_cast<void (*)(void*, Handle*, int32_t)>(g.base + kHandleFor)(car, &h, 2);
            if (!h) continue;
            float box[7]; std::memcpy(box, body + 0xF0, sizeof box); // its two corners: the low one, a gap, the high one
            out[n].h = h; out[n].at = {(box[0] + box[4]) / 2, (box[1] + box[5]) / 2, box[2]}; // the middle, on the ground: where the game says it is
            ++n;
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {}
    return n;
}
#endif

// under the lock
inline void note(const char* what, uint32_t number, const V3& p)
{
    if (g.line_count >= 8) return;
    std::snprintf(g.lines[g.line_count++].text, sizeof g.lines[0].text, "ClearAir: the save's car %08X at (%.0f, %.0f, %.0f) %s", number, p.x, p.y, p.z, what);
}

// under the lock: a line for the log, written by the tick
inline void later(const char* text)
{
    if (g.line_count < 8) std::snprintf(g.lines[g.line_count++].text, sizeof g.lines[0].text, "%s", text);
}

// under the lock: a car was called
inline void begin_call()
{
    g.bring = kBring; g.round = 0; g.searching = g.answered = false; g.tried_count = 0; g.next_spot = true;
    g.passed = g.bare = g.held = 0; g.groundless = !g.dry;
    g.tell |= !g.dry;
}

// The call that makes a car, whoever makes it.
__declspec(noinline) inline uint64_t on_make(void* c) noexcept
{
    void* const back = _ReturnAddress();
    if (t_learning) { g_mod_way.store(back); uint64_t* const* const p = static_cast<uint64_t**>(c); if (p && p[1]) *p[1] = 0; return 0; }
    const bool was = t_by_mod;
    t_by_mod = back == g_mod_way.load(std::memory_order_relaxed);
    const uint64_t r = g.make(c);
    t_by_mod = was;
    return r;
}
// The game's own program orders a stored car. setup: 0x60 bytes, +0x00 the number of the stored car, +0x20 the place.
inline uint64_t on_order(void* setup, uint64_t b, uint64_t c, uint64_t d) noexcept
{
    if (!g_active.load(std::memory_order_relaxed) || !setup) return g.order(setup, b, c, d);
    if (t_by_mod) { g_mod_cars.fetch_add(1, std::memory_order_relaxed); return g.order(setup, b, c, d); }
    alignas(32) uint8_t mine[0x60];
    std::memcpy(mine, setup, sizeof mine);
    V3 p; uint32_t number;
    std::memcpy(&p, mine + 0x20, 12); std::memcpy(&number, mine, 4);
    if (number == kScooter) { // the one who brings the car: not a car of the save
        AcquireSRWLockExclusive(&g.lock);
        const bool come = g.known && g.clear >= kSettled;
        if (come) { static Car all[kMost]; g.ride_count = cars(all, kMost); for (uint32_t i = 0; i < g.ride_count; ++i) g.ride_before[i] = all[i].h; g.ride = kPatience; }
        ReleaseSRWLockExclusive(&g.lock);
        if (come) return g.order(setup, b, c, d);
        const float out = 1.0e6f; std::memcpy(mine + 0x20, &out, 4);
        return g.order(mine, b, c, d);
    }
    static Car seen[kMost];
    AcquireSRWLockExclusive(&g.lock);
    const uint32_t have = g.place_count < kPlaces ? g.place_count : kPlaces;
    bool old = false;
    for (uint32_t i = 0; i < have && !old; ++i) old = flat(g.places[i], p) < 1.f && std::fabs(g.places[i].z - p.z) < 3.f;
    const bool under = waits_under(p, g.player, 3.f);                                                    // that is how a call begins, whatever was refused here before
    const bool there = g.bring > 0.0 && g.answered && flat(p, g.answer) < 3.f;                          // the same call goes on: now at the place we gave
    State::Left* back = nullptr;                                                                         // one we know, put away and wanted again where it stood
    for (State::Left& k : g.left) if (k.number && flat(k.at, p) < (back ? flat(back->at, p) : 15.f) && std::fabs(k.at.z - p.z) < 6.f) back = &k;
    const bool theirs = !g_mod_way.load(std::memory_order_relaxed) && !old && !under && !there && !back && g.bring <= 0.0 && flat(p, g.player) < 40.f && std::fabs(p.z - g.player.z) < 25.f; // nobody knows who asks
    if (theirs && g.known && g.clear >= kSettled) { ReleaseSRWLockExclusive(&g.lock); g_mod_cars.fetch_add(1, std::memory_order_relaxed); return g.order(setup, b, c, d); }
    const bool refuse = !g.known || g.clear < kSettled || !(under || there || back);
    if (refuse) {
        ++g.refused;
        if (!old) { g.places[g.place_count++ % kPlaces] = p; note("held back", number, p); }
    } else if (back && !under && !there) {
        bool waiting = false;
        for (const State::Left& k : g.left) waiting |= k.back > 0.0;
        if (!waiting) { g.back_count = cars(seen, kMost); for (uint32_t i = 0; i < g.back_count; ++i) g.back_before[i] = seen[i].h; }
        if (back->back <= 0.0) note("is back where it was left", number, p);
        back->at = p; back->back = kPatience;
    } else {
        g.before_count = cars(seen, kMost);
        for (uint32_t i = 0; i < g.before_count; ++i) g.before[i] = seen[i].h;
        note(there ? "is set at its place" : "was called", number, p);
        if (under && !there) begin_call();
        g.wanted_number = number; g.wanted = p; g.wait = kPatience;
    }
    ReleaseSRWLockExclusive(&g.lock);
    if (!refuse) return g.order(setup, b, c, d);
    const float out = 1.0e6f; std::memcpy(mine + 0x20, &out, 4);
    return g.order(mine, b, c, d);
}

// Is this search that of the call: around the player (at any height: on one estate the game takes a height of its own), or around one of the old land's own places.
inline bool search_of_call(const V3& at, const V3& player)
{
    if (flat(at, player) < 15.f) return true;
    for (const auto& c : kOldCentres) if (std::hypot(at.x - c[0], at.y - c[1]) < 2.f && std::fabs(at.z - c[2]) < 2.f) return true;
    return false;
}
// The game begins a search for places on roads. what: +0x10 around where, +0x20 which kind of places (bit 0: at the side of the road, the only kind it then takes without asking for a footpath).
inline uint32_t on_search(const uint8_t* what) noexcept
{
    const uint32_t id = g.search_new(what);
    if (!g_active.load(std::memory_order_relaxed) || !what) return id;
    V3 at; uint32_t kind;
    std::memcpy(&at, what + 0x10, 12); std::memcpy(&kind, what + 0x20, 4);
    AcquireSRWLockExclusive(&g.lock);
    if (g.bring > 0.0 && g.known && (kind & 0xF) == 1) {
        if (search_of_call(at, g.player)) { g.searching = ++g.round > 1; g.search = id; } // the first one finds nothing
        else if (++g.passed <= 3) { // somebody else's, or a place of the game's own that is not known here
            char t[200]; std::snprintf(t, sizeof t, "ClearAir: a search went by during the call: around (%.1f, %.1f, %.1f), %.0f m from the player", at.x, at.y, at.z, flat(at, g.player)); later(t);
        }
    }
    ReleaseSRWLockExclusive(&g.lock);
    return id;
}
// The places found are handed over. The record: +0x12C how many, +0x130 the list, 0x50 bytes each: +0x00 the place, +0x10 which way a car faces there.
inline uint64_t on_found(uint32_t id, void* out) noexcept
{
    bool ours = false; V3 to{}, me{}; uint32_t turn = 0;
    if (g_active.load(std::memory_order_relaxed)) {
        AcquireSRWLockExclusive(&g.lock);
        if (g.searching && g.search == id) {
            g.searching = false;
            if (g.bring > 0.0 && g.dry) { ours = g.answered = g.next_spot = true; g.dry = false; to = g.answer = g.spot; me = g.player; turn = g.tried_count; g.tried[g.tried_count++ % kTried] = to; }
            else if (g.bring > 0.0 && !g.bare++) later("ClearAir: a search of the call got no answer: no dry, flat, free ground beside the player just then");
        }
        ReleaseSRWLockExclusive(&g.lock);
    }
    uint8_t* const record = ours ? g.search_of(id) : nullptr;
    if (!record) return g.found(id, out);
    alignas(16) static uint8_t place[0x50]; // the game's programs run one after the other
    std::memset(place, 0, sizeof place);
    // across the line to the player, so that neither the car nor the room it needs behind it touches them
    const float away = (std::max)(0.1f, flat(to, me)), side = turn & 1 ? -1.f : 1.f;
    const float way[4] = {side * -(to.y - me.y) / away, side * (to.x - me.x) / away, 0.f, 0.f};
    std::memcpy(place, &to, 12); std::memcpy(place + 0x10, way, 16);
    uint32_t count; uint8_t* list; const uint32_t mine = 1; uint8_t* const mine_list = place;
    std::memcpy(&count, record + 0x12C, 4); std::memcpy(&list, record + 0x130, 8);
    std::memcpy(record + 0x130, &mine_list, 8); std::memcpy(record + 0x12C, &mine, 4);
    const uint64_t r = g.found(id, out); // copies it for the program that asked
    std::memcpy(record + 0x12C, &count, 4); std::memcpy(record + 0x130, &list, 8);
    return r;
}

// The free calls of a day: (now, the last counted day, five places for the answer; the fourth is the days). That day is kept as its midnight.
inline std::atomic<uint32_t> g_last_day{0}, g_days[4]{}, g_day_count{0};
inline std::atomic<bool> g_free{false};
inline uint64_t on_since(void* c) noexcept
{
    uint64_t* const* const p = static_cast<uint64_t**>(c);
    uint32_t day = 0; uint64_t days = 0;
    if (g_active.load(std::memory_order_relaxed) && p && p[0]) { day = static_cast<uint32_t>(p[0][1]); days = p[0][5]; }
    const uint64_t r = g.since(c);
    if (!day || day % 86400 >= 60) { g_last_day.store(0); return r; }
    g_last_day.store(day);
    for (const auto& k : g_days) if (k.load() == day && days) { int32_t n; std::memcpy(&n, reinterpret_cast<void*>(days), 4); if (n < 1) { n = 1; std::memcpy(reinterpret_cast<void*>(days), &n, 4); g_free.store(true); } break; }
    return r;
}
inline uint64_t on_unlocked(void* c) noexcept
{
    uint64_t* const* const p = static_cast<uint64_t**>(c);
    if (g_active.load(std::memory_order_relaxed) && p && p[0] && static_cast<uint32_t>(p[0][0]) == kMoreCalls)
        if (const uint32_t day = g_last_day.exchange(0)) { bool have = false; for (const auto& k : g_days) have |= k.load() == day; if (!have) g_days[g_day_count++ % 4].store(day); }
    return g.unlocked(c);
}
// "Is this place in a zone without deliveries?", asked of the place we gave: no.
inline uint64_t on_volumes(void* c) noexcept
{
    uint64_t* const* const p = static_cast<uint64_t**>(c);
    bool mine = false;
    if (g_active.load(std::memory_order_relaxed) && p && p[0] && p[0][0]) {
        V3 at; float reach; std::memcpy(&at, reinterpret_cast<void*>(p[0][0]), 12); std::memcpy(&reach, reinterpret_cast<uint8_t*>(p[0][0]) + 0x20, 4);
        AcquireSRWLockShared(&g.lock); mine = g.bring > 0.0 && g.answered && reach == 20.f && flat(at, g.answer) < 0.5f; ReleaseSRWLockShared(&g.lock);
    }
    const uint64_t r = g.volumes(c);
    if (mine && p[1]) *p[1] = 0;
    return r;
}

// "At which of their estates is the player?": at none, while a car is called. The game knows that answer: it is the one of a player without estates.
inline uint64_t on_estates(void* c) noexcept
{
    uint64_t* const* const p = static_cast<uint64_t**>(c);
    const uint64_t r = g.estates(c);
    if (!g_active.load(std::memory_order_relaxed) || !p || !p[1] || !*p[1]) return r;
    AcquireSRWLockExclusive(&g.lock);
    const bool hold = g.bring > 0.0;
    if (hold && !g.held++) later("ClearAir: the old land's estates do not count while the car is called");
    ReleaseSRWLockExclusive(&g.lock);
    if (hold) *p[1] = 0;
    return r;
}

// a native of the game: +0x00 its arguments, +0x08 where the answer goes
inline std::atomic<bool> g_asked{false};
inline uint64_t on_area(void* c) noexcept
{
    uint64_t* const* const p = static_cast<uint64_t**>(c);
    const bool mine = g_active.load(std::memory_order_relaxed) && p && p[0] && static_cast<uint32_t>(p[0][0]) == kDeliveries;
    const uint64_t r = g.area(c);
    if (mine && p[1]) { *p[1] = 0; g_asked.store(true, std::memory_order_relaxed); }
    return r;
}

inline bool ground_at(float x, float y, float from, float& z, float& up)
{
    alignas(16) float h[4]{}, normal[4]{};
    if (!yes(g.ground, {two(x, y), one(from), reinterpret_cast<uint64_t>(h), reinterpret_cast<uint64_t>(normal)}, false) || !std::isfinite(h[0])) return false;
    z = h[0]; up = normal[2];
    return true;
}
// flat, dry, open ground of a car's size
inline bool room_at(float x, float y, const V3& me, const Handle& ped, float& z)
{
    float up;
    if (!ground_at(x, y, me.z + 3.f, z, up) || up < 0.85f || std::fabs(z - me.z) > 6.f) return false;
    for (const V3& k : {V3{2.4f, 0, 0}, V3{-2.4f, 0, 0}, V3{0, 2.4f, 0}, V3{0, -2.4f, 0}}) {
        float e, u;
        if (!ground_at(x + k.x, y + k.y, me.z + 3.f, e, u) || std::fabs(e - z) > 1.2f) return false;
    }
    alignas(16) float sea[4]{};
    if (yes(g.water, {two(x, y), one(z + 2.f), reinterpret_cast<uint64_t>(sea)}, false) && sea[0] > z + 0.3f) return false;
    return !yes(g.taken, {two(x, y), one(z + 1.2f), one(2.4f), 0, 1, 1, 1, 0, ped.a, ped.b, 0}, false);
}
inline bool beside(const V3& me, const Handle& ped, float facing, V3& out, const V3* not_here = nullptr, uint32_t not_count = 0)
{
    for (const float r : {6.f, 8.f, 11.f, 15.f, 20.f, 27.f, 35.f, 45.f})
        for (int k = 0; k < 12; ++k) { // in front to the right first, then around
            const float a = facing + 0.0174533f * static_cast<float>(-40 + 30 * (k & 1 ? (k + 1) / 2 : -k / 2));
            const float x = me.x - std::sin(a) * r, y = me.y + std::cos(a) * r;
            float z;
            bool used = false;
            for (uint32_t i = 0; i < not_count && !used; ++i) used = std::hypot(x - not_here[i].x, y - not_here[i].y) < 4.f;
            if (used) continue;
            if (room_at(x, y, me, ped, z)) { out = {x, y, z}; return true; }
        }
    return false;
}

inline void emit(const char* name, const std::string& text)
{
    if (g.host->emit_event) (void)g.host->emit_event(g.host->ctx, {name, std::strlen(name)}, {text.data(), text.size()}, 0);
}
inline void tell_no_ground() { emit("atlasvi:say", "{\"text\":\"Your car can't come here, it needs flat, dry ground nearby\",\"seconds\":5}"); }
inline void tell_not_brought() { emit("atlasvi:say", "{\"text\":\"Your car couldn't be brought here\",\"seconds\":5}"); }
inline void tell_here() // once per call: the game may set it back to its own place for a moment
{
    const ULONGLONG now = GetTickCount64();
    if (g.said && now - g.said < 4000) return;
    g.said = now;
    emit("atlasvi:say", "{\"text\":\"Your car is here\",\"seconds\":4}");
}
inline void tell_cars()
{
    std::string t = "{\"cars\":[";
    char b[160];
    for (const Called& k : g.called) {
        if (!k.h || k.waits > 0.0) continue;
        std::snprintf(b, sizeof b, "%s{\"id\":%u,\"name\":\"%s\",\"hidden\":%s,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f}", t.back() == '[' ? "" : ",", k.id, k.name, k.hidden ? "true" : "false", k.last.x, k.last.y, k.last.z);
        t += b;
    }
    AcquireSRWLockShared(&g.lock);
    for (const State::Left& k : g.left) {
        if (!k.number) continue;
        std::snprintf(b, sizeof b, "%s{\"id\":%u,\"name\":\"%s\",\"hidden\":%s,\"x\":%.1f,\"y\":%.1f,\"z\":%.1f}", t.back() == '[' ? "" : ",", k.id, k.name, k.hidden ? "true" : "false", k.at.x, k.at.y, k.at.z);
        t += b;
    }
    ReleaseSRWLockShared(&g.lock);
    emit("clearair:cars", t + "]}");
}
inline bool is_scooter(const Handle& h)
{
    vise_native_ctx_v1 c;
    return ask(g.model, {h.a, h.b}, c) && c.return_count && static_cast<uint32_t>(c.returns[0]) == kScooter;
}
// out of sight and hearing, or back again beside the car it brought
inline void send_rider(bool away, const V3& me)
{
    vise_native_ctx_v1 c;
    const Handle h = g.rider;
    Handle who;
    if (ask(g.driver, {h.a, h.b, static_cast<uint32_t>(-1)}, c) && c.return_count >= 2) who = {c.returns[0], c.returns[1]};
    (void)ask(g.seen, {h.a, h.b, away ? 0u : 1u}, c);
    if (who) { (void)ask(g.seen, {who.a, who.b, away ? 0u : 1u}, c); if (g.hush) (void)ask(g.hush, {who.a, who.b, away ? 1u : 0u}, c); }
    if (!away) return;
    (void)ask(g.solid, {h.a, h.b, 0, 0, 0}, c);
    (void)ask(g.put, {h.a, h.b, two(me.x, me.y), one(me.z + 450.f), one(0.f), 0, 1, one(-1.f)}, c);
    (void)ask(g.hold, {h.a, h.b, 1}, c);
}
inline void name_of(Called& k)
{
    vise_native_ctx_v1 c;
    char text[256]{};
    if (ask(g.model, {k.h.a, k.h.b}, c) && c.return_count) {
        const uint64_t model = c.returns[0];
        if (ask(g.title, {model}, c) && c.return_count) k.words = static_cast<uint32_t>(c.returns[0]), (void)ask(g.words, {c.returns[0] & 0xFFFFFFFF, reinterpret_cast<uint64_t>(text), 255}, c);
    }
    size_t n = 0;
    for (const char* q = text; *q && n + 1 < sizeof k.name; ++q) if (*q >= ' ' && *q < 127 && *q != '"' && *q != '\\') k.name[n++] = *q;
    k.name[n] = 0;
    if (!n) std::memcpy(k.name, "Car", 4);
}
// The mark on the map: hung on the car itself, or (h empty) at a place.
inline void mark_away(uint32_t& mark)
{
    vise_native_ctx_v1 c;
    if (mark && yes(g.mark_there, {mark}, false)) { alignas(16) uint32_t id[4]{mark}; (void)ask(g.mark_off, {reinterpret_cast<uint64_t>(id)}, c); }
    mark = 0;
}
inline void mark_it(uint32_t& mark, uint32_t& colour, const Handle& h, const V3& at, uint32_t words, uint32_t want)
{
    if (!g.mark_there || !g.mark_off) return;
    vise_native_ctx_v1 c;
    if (!mark || !yes(g.mark_there, {mark}, false)) {
        const bool made = h ? ask(g.mark_on, {kMark, h.a, h.b, kOnCar, 0, 0, 0, 1}, c) : ask(g.mark_at, {kMark, two(at.x, at.y), one(at.z)}, c);
        mark = made && c.return_count ? static_cast<uint32_t>(c.returns[0]) : 0; colour = 0;
        if (!mark) return;
        (void)ask(g.mark_look, {mark, kCarPicture, 1}, c);
        if (words) (void)ask(g.mark_name, {mark, words}, c);
    }
    if (colour != want) { // after the picture: that sets the colour back
        const bool grey = want == kGrey;
        if (grey ? g.mark_more : colour ? g.mark_less : 0) (void)ask(grey ? g.mark_more : g.mark_less, {mark, kGreyLook}, c);
        if (g.mark_colour && (grey || colour)) (void)ask(g.mark_colour, {mark, grey ? 1u : 0u, grey ? kGrey : 0u}, c);
    }
    colour = want;
}
inline void set_hidden(Called& k, bool hidden)
{
    vise_native_ctx_v1 c;
    if (k.hidden == hidden) return;
    k.hidden = hidden; g.changed = true;
    (void)ask(g.hold, {k.h.a, k.h.b, hidden ? 1u : 0u}, c);
    (void)ask(g.solid, {k.h.a, k.h.b, hidden ? 0u : 1u, 0, 0}, c);
    (void)ask(g.seen, {k.h.a, k.h.b, hidden ? 0u : 1u}, c);
}
inline float facing_of(const Handle& ped)
{
    vise_native_ctx_v1 c; float f = 0.f;
    if (ask(g.heading, {ped.a, ped.b}, c) && c.return_count) std::memcpy(&f, c.returns, 4);
    return f;
}

inline void place(Called& k, const V3& me, const Handle& ped, const V3& now)
{
    char t[200];
    float z, up;
    g.changed = true;
    const bool good = std::hypot(now.x - me.x, now.y - me.y) < kBeside && ground_at(now.x, now.y, now.z + 2.f, z, up) && std::fabs(now.z - z) < 2.f && std::fabs(now.z - me.z) < 8.f;
    if (good) { std::snprintf(t, sizeof t, "ClearAir: the called car (%s) stands well at (%.0f, %.0f, %.0f)", k.name, now.x, now.y, now.z); line(t); k.last = now; set_hidden(k, false); tell_here(); return; }
    vise_native_ctx_v1 c;
    const float facing = facing_of(ped);
    V3 to;
    if (!beside(me, ped, facing, to)) {
        if (k.last.x < 1.0e8f) { // it exists already and stood somewhere: back there with it
            (void)ask(g.put, {k.h.a, k.h.b, two(k.last.x, k.last.y), one(k.last.z + 0.3f), one(facing), 0, 1, one(-1.f)}, c);
            (void)ask(g.settle, {k.h.a, k.h.b, 0, 0, 0}, c);
            line("ClearAir: no dry, flat ground near the player: the called car stays where it was"); tell_no_ground();
            return;
        }
        if (++k.tries == 1) line("ClearAir: no dry, flat ground beside the player for the called car yet");
        if (k.tries > 100) k.last = now; // about ten seconds: it stays where the game has put it
        return;
    }
    k.tries = 0;
    set_hidden(k, false);
    (void)ask(g.put, {k.h.a, k.h.b, two(to.x, to.y), one(to.z + 0.9f), one(facing), 0, 1, one(-1.f)}, c);
    (void)ask(g.settle, {k.h.a, k.h.b, 0, 0, 0}, c);
    std::snprintf(t, sizeof t, "ClearAir: the called car (%s) came from (%.0f, %.0f, %.0f) to (%.0f, %.0f, %.0f), the player is at (%.0f, %.0f, %.0f)", k.name, now.x, now.y, now.z, to.x, to.y, to.z, me.x, me.y, me.z);
    line(t);
    k.last = {to.x, to.y, to.z + 0.9f};
    tell_here();
}

// ---- a Save's new land goes in ----
inline void hold_cars()
{
    static Car all[kMost];
    vise_native_ctx_v1 c;
    const uint32_t n = cars(all, kMost);
    g.held_count = 0;
    for (uint32_t i = 0; i < n; ++i) {
        bool still = all[i].h == g.rider; // the rider waits high up in the air, a hidden car is held already
        for (const Called& k : g.called) still |= k.h == all[i].h && k.hidden;
        if (still) continue;
        State::Held& k = g.held_cars[g.held_count++];
        k = {all[i].h, all[i].at};
        if (g.speed && ask(g.speed, {k.h.a, k.h.b, 0}, c) && c.return_count >= 2) k.way[0] = c.returns[0], k.way[1] = c.returns[1] & 0xFFFFFFFF;
        (void)ask(g.hold, {k.h.a, k.h.b, 1}, c);
    }
    g.holding = true; g.hold_left = 70.0;
    if (g.held_count) { char t[120]; std::snprintf(t, sizeof t, "ClearAir: %u cars are held still, new land goes in", g.held_count); line(t); }
}
// Is something solid right under it: a road, a bridge, a floor (or the land)? The car itself does not count
inline bool stands_on(const State::Held& k)
{
    vise_native_ctx_v1 c;
    if (!g.ray || !g.ray_said || !ask(g.ray, {two(k.at.x, k.at.y), one(k.at.z + 1.f), two(k.at.x, k.at.y), one(k.at.z - 3.f), kLandAndThings, k.h.a, k.h.b, 7}, c)) return false;
    const uint64_t test = c.returns[0] & 0xFFFFFFFF;
    alignas(16) int32_t hit[4]{};
    alignas(16) float where[4]{}, faces[4]{};
    alignas(16) uint64_t what[2]{};
    return test && ask(g.ray_said, {test, reinterpret_cast<uint64_t>(hit), reinterpret_cast<uint64_t>(where), reinterpret_cast<uint64_t>(faces), reinterpret_cast<uint64_t>(what), 0}, c) && (hit[0] & 0xFF);
}
// True: this car needs no more. The ground under it answers again, or there never was any (a boat, a plane)
inline bool let_go(State::Held& k, bool at_once)
{
    vise_native_ctx_v1 c;
    float z = 0.f, up = 0.f, lift = 0.f;
    const bool near_ = ground_at(k.at.x, k.at.y, k.at.z + 2.f, z, up);
    if (near_ && z > k.at.z + 0.3f) lift = z - k.at.z; // the land came up a little
    else if (!near_ && stands_on(k)) {}                       // in a tunnel, on a floor: all is well, whatever lies over it
    else if (!near_ && ground_at(k.at.x, k.at.y, k.at.z + 150.f, z, up) && z > k.at.z) lift = z - k.at.z; // or it lies over the car now
    else if (!near_ && !at_once) return false;
    if (lift > 0.f) {
        const float facing = facing_of(k.h);
        (void)ask(g.put, {k.h.a, k.h.b, two(k.at.x, k.at.y), one(k.at.z + lift + 0.9f), one(facing), 0, 1, one(-1.f)}, c);
        char t[160]; std::snprintf(t, sizeof t, "ClearAir: the land came up under a car at (%.0f, %.0f): %.1f m higher with it", k.at.x, k.at.y, lift); line(t);
        for (Called& o : g.called) if (o.h == k.h) o.last = {k.at.x, k.at.y, k.at.z + lift + 0.9f};
    }
    (void)ask(g.hold, {k.h.a, k.h.b, 0}, c);
    if (lift > 0.f) (void)ask(g.settle, {k.h.a, k.h.b, 0, 0, 0}, c);
    else if (g.set_speed) (void)ask(g.set_speed, {k.h.a, k.h.b, k.way[0], k.way[1]}, c);
    return true;
}
inline void ground_tick(double dt)
{
    const int now = g_ground.load();
    if (!g.holding) { if (now == 1) hold_cars(); else if (now == 2) g_ground.store(0); return; }
    g.hold_left -= dt;
    static double wait = 0.0;
    if (now == 1 && g.hold_left > 0.0) { wait = 0.0; return; } // more than a minute without a word: nobody does anything any more
    if (now == 1) g_ground.store(2), g.hold_left = 0.0;
    else if (g.hold_left > 8.0) g.hold_left = 8.0;             // the ground is said to be there: it answers after some pictures
    if ((wait -= dt) > 0.0) return;
    wait = 0.05;
    uint32_t left = 0;
    for (uint32_t i = 0; i < g.held_count; ++i) if (!let_go(g.held_cars[i], g.hold_left <= 0.0)) g.held_cars[left++] = g.held_cars[i];
    g.held_count = left;
    if (!left) { g.holding = false; g_ground.store(0); }
}
// How a mod's call comes back: asked once with an empty order that never reaches the game.
inline void learn_way()
{
    if (g.learned || !g.making || !g.make_name || g.learn_tries >= 20) return;
    ++g.learn_tries;
    vise_native_ctx_v1 c;
    t_learning = true;
    (void)ask(g.make_name, {0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0}, c);
    t_learning = false;
    g.learned = g_mod_way.load() != nullptr;
    if (g.learned) line("ClearAir: cars that mods make are told from those of the save"); else if (g.learn_tries == 20) line("ClearAir: who makes a car is not known here, its place decides");
}

inline void tick(bool on, double dt)
{
    if (!g.hooked) return;
    ground_tick(dt);
    AcquireSRWLockExclusive(&g.lock); const bool list = g.list_asked; g.list_asked = false; ReleaseSRWLockExclusive(&g.lock);
    if (list) tell_cars(); // always answered, also with none and in the ordinary game
    if (!on) {
        if (g_active.exchange(false)) { for (State::Left& k : g.left) mark_away(k.mark); // never a call into the game while the lock is held: its programs hold the game's own lock when they come to ours
            AcquireSRWLockExclusive(&g.lock); g.place_count = 0; g.known = false; for (State::Left& k : g.left) k = {}; g.clear = g.wait = 0.0; g.ride = g.bring = 0.0; g.searching = false; g.wish_count = 0; ReleaseSRWLockExclusive(&g.lock); g.rider = {}; for (Called& k : g.called) { if (k.h) set_hidden(k, false); mark_away(k.mark); k = {}; } g.changed = false; tell_cars(); }
        return;
    }
    if (!g_active.exchange(true)) emit("clearair:scooter?", "{}");
    static bool told_area = false;
    if (!told_area && g_asked.load(std::memory_order_relaxed)) { told_area = true; line("ClearAir: the phone's app may call a car everywhere here"); }
    static bool told_free = false;
    if (!told_free && g_free.load(std::memory_order_relaxed)) { told_free = true; line("ClearAir: the free calls do not run out here"); }
    static double next = 0.0, since = 0.0;
    next -= dt; since += dt;
    if (next > 0.0) return;
    const double gone = since;
    next = 0.1; since = 0.0;
    learn_way();
    static uint32_t told_cars = 0;
    if (const uint32_t m = g_mod_cars.load(std::memory_order_relaxed); m != told_cars && told_cars < 3) { told_cars = m; line("ClearAir: a mod makes a car, that is none of the save's"); }

    vise_native_ctx_v1 c;
    Handle ped; V3 me{}; bool alive = false;
    if (ask(g.me, {}, c) && c.return_count >= 2) ped = {c.returns[0], c.returns[1]};
    if (ped && ask(g.coords, {ped.a, ped.b, 1}, c) && c.return_count >= 2) { std::memcpy(&me, c.returns, 12); alive = !yes(g.dead, {ped.a, ped.b}, true); }
    const bool clear = alive && !yes(g.black, {}, true);

    static double next_dry = 0.0;
    next_dry -= gone;
    V3 tried[kTried]; uint32_t tried_count = 0; bool behind = false;
    AcquireSRWLockExclusive(&g.lock);
    if (g.next_spot) { g.next_spot = false; next_dry = 0.0; }
    if (g.bring > 0.0) { tried_count = (std::min)(g.tried_count, kTried); std::memcpy(tried, g.tried, sizeof tried); behind = g.scooter; } // the rider shows up only out of sight, just behind the car
    ReleaseSRWLockExclusive(&g.lock);
    const bool try_dry = clear && next_dry <= 0.0 && !g.holding; // no look for a place while the ground is away: the last one counts
    V3 spot{};
    const bool dry = try_dry && beside(me, ped, facing_of(ped) + (behind ? 3.1415927f : 0.f), spot, tried, tried_count);
    if (try_dry) next_dry = 0.5;

    static Car now[kMost];
    State::Line said[8]; uint32_t lines = 0;
    bool look = false, tell = false; V3 wanted{}; uint32_t wanted_number = 0; State::Left left{}, behind_us[kCalled];
    State::Wish wishes[16]; uint32_t wish_count = 0;
    AcquireSRWLockExclusive(&g.lock);
    g.known = alive;
    if (alive) g.player = me;
    g.clear = clear ? g.clear + gone : 0.0;
    if (try_dry) { g.dry = dry; if (dry) g.spot = spot; }
    const bool seen_rider = g.scooter, await_rider = g.ride > 0.0;
    if (await_rider) g.ride -= gone;
    tell = g.tell; g.tell = false;
    for (uint32_t w = 0; w < g.wish_count; ++w) for (State::Left& k : g.left) if (k.number && (!g.wishes[w].id || g.wishes[w].id == k.id) && k.hidden != g.wishes[w].hidden) k.hidden = g.wishes[w].hidden, g.changed = true;
    wish_count = g.wish_count; std::memcpy(wishes, g.wishes, sizeof wishes); g.wish_count = 0;
    lines = g.line_count; std::memcpy(said, g.lines, sizeof said); g.line_count = 0;
    if (g.wait > 0.0) { look = true; wanted = g.wanted; wanted_number = g.wanted_number; for (const State::Left& k : g.left) if (k.number == wanted_number) left = k; if ((g.wait -= gone) <= 0.0) line("ClearAir: the called car did not come"); }
    if (g.bring > 0.0) g.bring -= gone;
    for (State::Left& k : g.left) if (k.back > 0.0 && (k.back -= gone) <= 0.0) line("ClearAir: a called car was not made again");
    std::copy(std::begin(g.left), std::end(g.left), behind_us);
    ReleaseSRWLockExclusive(&g.lock);
    for (uint32_t i = 0; i < lines; ++i) line(said[i].text);
    if (tell) tell_no_ground();
    bool any = false;
    for (const Called& k : g.called) any |= static_cast<bool>(k.h);
    for (const State::Left& k : g.left) any |= k.number != 0;
    if (!alive || (!look && !any && !await_rider && !g.rider && !g.changed)) return;

    const uint32_t n = cars(now, kMost);
    if (await_rider && !g.rider) for (uint32_t i = 0; i < n; ++i) {
        bool old = false;
        for (uint32_t k = 0; k < g.ride_count && !old; ++k) old = g.ride_before[k] == now[i].h;
        if (old || !is_scooter(now[i].h)) continue;
        AcquireSRWLockExclusive(&g.lock); g.ride = 0.0; ReleaseSRWLockExclusive(&g.lock);
        g.rider = now[i].h; g.rider_away = false;
        line(seen_rider ? "ClearAir: a rider brings the car" : "ClearAir: the rider who brings the car stays out of sight");
        break;
    }
    if (g.rider) {
        const Car* it = nullptr;
        for (uint32_t i = 0; i < n && !it; ++i) if (now[i].h == g.rider) it = &now[i];
        if (!it) { g.rider = {}; line("ClearAir: the rider is gone"); }
        else if (!seen_rider && (!g.rider_away || std::hypot(it->at.x - me.x, it->at.y - me.y, it->at.z - me.z) < 300.f)) { g.rider_away = true; send_rider(true, me); } // the game sets them beside the car: away again
    }
    const auto known = [](const Handle& h) { for (const Called& k : g.called) if (k.h == h) return true; return false; };
    const auto new_room = []() -> Called& { // a free place, or that of the oldest
        Called* room = &g.called[0];
        for (Called& k : g.called) { if (!k.h) { room = &k; break; } if (k.id < room->id) room = &k; }
        if (room->h) set_hidden(*room, false);
        mark_away(room->mark); *room = {};
        return *room;
    };
    for (const State::Left& was : behind_us) { // made again where it was left: from now on it is that car once more
        if (!was.number || was.back <= 0.0) continue;
        float least = 15.f; const Car* mine = nullptr;
        for (uint32_t i = 0; i < n; ++i) {
            const float d = flat(now[i].at, was.at);
            bool other = d >= least || std::fabs(now[i].at.z - was.at.z) > 6.f || known(now[i].h);
            for (uint32_t k = 0; k < g.back_count && !other; ++k) other = g.back_before[k] == now[i].h;
            for (const State::Left& k : behind_us) other |= k.number && k.id != was.id && flat(now[i].at, k.at) < d; // the one that stood beside it
            if (!other && !is_scooter(now[i].h)) least = d, mine = &now[i];
        }
        if (!mine) continue;
        uint32_t old_mark = 0;
        AcquireSRWLockExclusive(&g.lock); for (State::Left& k : g.left) if (k.number && k.id == was.id) { old_mark = k.mark; k = {}; } ReleaseSRWLockExclusive(&g.lock);
        mark_away(old_mark);
        Called& room = new_room();
        room.h = mine->h; room.number = was.number; room.id = was.id; room.turn = was.turn; room.last = mine->at; name_of(room);
        g.changed = true;
        char t[200]; std::snprintf(t, sizeof t, "ClearAir: the called car (%s) is there again at (%.0f, %.0f, %.0f)", room.name, mine->at.x, mine->at.y, mine->at.z); line(t);
        if (was.hidden) set_hidden(room, true);
    }
    if (look) {
        float least = 25.f; const Car* mine = nullptr;
        for (uint32_t i = 0; i < n; ++i) {
            bool old = known(now[i].h);
            for (uint32_t k = 0; k < g.before_count && !old; ++k) old = g.before[k] == now[i].h;
            if (const float d = flat(now[i].at, wanted); !old && d < least && !is_scooter(now[i].h)) least = d, mine = &now[i];
        }
        if (mine) {
            AcquireSRWLockExclusive(&g.lock); g.wait = 0.0; uint32_t old_mark = 0; for (State::Left& k : g.left) if (k.number == wanted_number) { old_mark = k.mark; k = {}; } ReleaseSRWLockExclusive(&g.lock); mark_away(old_mark);
            Called& room = new_room();
            room.h = mine->h; room.number = wanted_number; name_of(room); room.last = mine->at; room.waits = kBring; // until it stands at the place we gave
            room.id = left.number ? left.id : g.next_id++;
        }
    }
    for (Called& k : g.called) {
        if (!k.h) continue;
        const Car* it = nullptr;
        for (uint32_t i = 0; i < n && !it; ++i) if (now[i].h == k.h) it = &now[i];
        if (!it) { if (k.waits > 0.0) { // unless it is made anew at the place given
                char t[200]; bool anew = false, silent;
                for (const Called& o : g.called) anew |= &o != &k && o.h && o.waits > 0.0; // it is there already, found a moment ago
                AcquireSRWLockExclusive(&g.lock);
                anew |= g.wait > 0.0; silent = !anew && !g.groundless;
                std::snprintf(t, sizeof t, "ClearAir: the game took the called car back (searches of this call: %u followed, %u answered, %u without ground, %u went by; lists of estates held back: %u)", g.round, g.tried_count, g.bare, g.passed, g.held);
                if (g.wait <= 0.0) g.bring = 0.0, g.searching = false;
                ReleaseSRWLockExclusive(&g.lock);
                line(anew ? "ClearAir: the called car is made anew at its place" : t);
                if (silent) tell_not_brought(); // without ground they have heard the reason already
            } else if (flat(k.last, me) > 60.f) { // left behind: the game keeps it, and so do we
                AcquireSRWLockExclusive(&g.lock);
                State::Left* room = &g.left[0];
                for (State::Left& o : g.left) { if (o.number == k.number) { room = &o; break; } if (!o.number) room = &o; }
                *room = {k.number, k.id, k.hidden, k.last}; std::memcpy(room->name, k.name, sizeof k.name); room->words = k.words; room->turn = k.turn; // its mark is made below
                ReleaseSRWLockExclusive(&g.lock);
                line("ClearAir: a called car was left far behind and is put away until the player comes back");
            }
            mark_away(k.mark); k = {}; g.changed = true; continue; }
        const bool mine = yes(g.inside, {ped.a, ped.b, k.h.a, k.h.b, 0, 0, 1}, false);
        for (uint32_t w = 0; w < wish_count; ++w) if ((!wishes[w].id || wishes[w].id == k.id) && !(wishes[w].hidden && mine)) set_hidden(k, wishes[w].hidden);
        if (k.waits > 0.0) { // on its way: only the game moves it now
            bool there;
            AcquireSRWLockExclusive(&g.lock);
            there = g.answered && flat(it->at, g.answer) < 8.f && std::fabs(it->at.z - g.answer.z) < 4.f;
            if (there) g.bring = 0.0, g.searching = false;
            ReleaseSRWLockExclusive(&g.lock);
            k.last = it->at;
            if (there) {
                k.waits = 0.0; k.turn = ++g.turns; g.changed = true; set_hidden(k, false);
                char t[200]; std::snprintf(t, sizeof t, "ClearAir: the called car (%s) stands at (%.0f, %.0f, %.0f), the player is at (%.0f, %.0f, %.0f)", k.name, it->at.x, it->at.y, it->at.z, me.x, me.y, me.z); line(t);
                tell_here();
            } else if ((k.waits -= gone) <= 0.0) { k.waits = 0.0; k.turn = ++g.turns; g.changed = true; line("ClearAir: the called car has stopped waiting"); }
            continue;
        }
        if (!mine && waits_under(it->at, me, 10.f) && k.last.z > it->at.z + 5.f) { // called once more: the game has set it under the player to wait
            AcquireSRWLockExclusive(&g.lock); if (g.bring <= 0.0) begin_call(); ReleaseSRWLockExclusive(&g.lock);
            line("ClearAir: a car that is here already was called");
            k.waits = kBring; k.last = it->at; g.changed = true;
            continue;
        }
        const bool jumped = flat(it->at, k.last) > 30.f || std::fabs(it->at.z - k.last.z) > 30.f;
        if (!jumped || mine) { k.last = it->at; continue; } // stands, drives, or travels with the player
        place(k, me, ped, it->at);
    }
    static double next_mark = 0.0;
    if (g.changed || (next_mark -= gone) <= 0.0) {
        next_mark = 1.0;
        uint32_t latest = 0;
        for (const Called& k : g.called) if (k.h && k.waits <= 0.0) latest = (std::max)(latest, k.turn);
        for (const State::Left& k : g.left) if (k.number) latest = (std::max)(latest, k.turn);
        for (Called& k : g.called) {
            if (!k.h) continue;
            if (k.waits > 0.0 || yes(g.inside, {ped.a, ped.b, k.h.a, k.h.b, 0, 0, 1}, false)) mark_away(k.mark); // on its way, or they sit in it: the player's arrow is there
            else mark_it(k.mark, k.colour, k.h, k.last, k.words, k.turn == latest ? kBlue : kGrey);
        }
        for (State::Left& k : g.left) if (k.number) mark_it(k.mark, k.colour, {}, k.at, k.words, k.turn == latest ? kBlue : kGrey);
    }
    if (g.changed) { g.changed = false; tell_cars(); }
}

inline void VISE_CALL asked_list(void*, vise_str_view_t, vise_str_view_t) { AcquireSRWLockExclusive(&g.lock); g.list_asked = true; ReleaseSRWLockExclusive(&g.lock); }
inline void VISE_CALL asked_hide(void*, vise_str_view_t, vise_str_view_t text)
{
    const std::string t(text.data ? text.data : "", text.data ? text.len : 0);
    const auto after = [&](const char* key) { size_t i = t.find(key); if (i == t.npos || (i = t.find(':', i)) == t.npos) return std::string(); i = t.find_first_not_of(" \t", i + 1); return i == t.npos ? std::string() : t.substr(i); };
    const std::string hidden = after("\"hidden\""), id = after("\"id\"");
    const bool yes_ = hidden.rfind("true", 0) == 0;
    if (!yes_ && hidden.rfind("false", 0) != 0) return; // not understood: nothing happens
    AcquireSRWLockExclusive(&g.lock);
    if (g.wish_count < 16) g.wishes[g.wish_count++] = {static_cast<uint32_t>(std::strtoul(id.c_str(), nullptr, 10)), yes_};
    ReleaseSRWLockExclusive(&g.lock);
}

inline void VISE_CALL asked_scooter(void*, vise_str_view_t, vise_str_view_t text)
{
    const std::string t(text.data ? text.data : "", text.data ? text.len : 0);
    const size_t i = t.find("\"on\"");
    if (i == t.npos) return;
    const bool on = t.find("true", i) != t.npos;
    if (!on && t.find("false", i) == t.npos) return;
    AcquireSRWLockExclusive(&g.lock); g.scooter = on; ReleaseSRWLockExclusive(&g.lock);
}

inline void VISE_CALL ground_goes(void*, vise_str_view_t, vise_str_view_t) { g_ground.store(1); }
inline void VISE_CALL ground_back(void*, vise_str_view_t, vise_str_view_t) { int one_ = 1; (void)g_ground.compare_exchange_strong(one_, 2); }

inline void begin(const vise_host_api_v1* host)
{
    g.host = host;
    char door[8]{}; // AtlasVI's door sets this for every game it opens: a map that is being built has no rider unless its setting says so
    g.scooter = !(GetEnvironmentVariableA("ATLASVI_BORROWED", door, sizeof door) == 1 && door[0] == '1');
    // the host is new enough for emit_event: clear_air.cpp checks for a later entry of the same list
    if (!host->resolve_native_name || !host->invoke_native || !host->register_hook) return;
    const auto find = [&](const char* name, uint64_t& to) { if (host->resolve_native_name(host->ctx, {name, std::strlen(name)}, &to) != VISE_OK) to = 0; return to != 0; };
    bool all = find("PLAYER::PLAYER_PED_ID", g.me) & find("ENTITY::GET_ENTITY_COORDS", g.coords) & find("ENTITY::IS_ENTITY_DEAD", g.dead) & find("CAMERA::IS_SCREEN_FADED_OUT", g.black);
    all = all & find("ENTITY::GET_ENTITY_HEADING", g.heading) & find("MISC::GET_GROUND_Z_AND_NORMAL_FOR_3D_COORD", g.ground) & find("WATER::GET_WATER_HEIGHT", g.water) & find("MISC::IS_POSITION_OCCUPIED", g.taken);
    all = all & find("ENTITY::_SET_ENTITY_COORDS_AND_HEADING_NO_OFFSET", g.put) & find("VEHICLE::SET_VEHICLE_ON_GROUND_PROPERLY", g.settle) & find("PED::IS_PED_IN_VEHICLE", g.inside);
    all = all & find("ENTITY::SET_ENTITY_VISIBLE", g.seen) & find("ENTITY::SET_ENTITY_COLLISION", g.solid) & find("ENTITY::FREEZE_ENTITY_POSITION", g.hold);
    (void)find("VEHICLE::_CREATE_VEHICLE_FROM_SETUP_ASYNC", g.make_name); (void)find("ENTITY::GET_ENTITY_VELOCITY", g.speed); (void)find("ENTITY::SET_ENTITY_VELOCITY", g.set_speed);
    (void)find("SHAPETEST::START_EXPENSIVE_SYNCHRONOUS_SHAPE_TEST_LOS_PROBE", g.ray); (void)find("SHAPETEST::GET_SHAPE_TEST_RESULT", g.ray_said);
    (void)find("VEHICLE::GET_PED_IN_VEHICLE_SEAT", g.driver); (void)find("AUDIO::STOP_PED_SPEAKING", g.hush);
    if (find("MAP::BLIP_ADD_FOR_ENTITY", g.mark_on) & find("MAP::BLIP_ADD_FOR_COORDS", g.mark_at) & find("MAP::REMOVE_BLIP", g.mark_off) & find("MAP::SET_BLIP_SPRITE", g.mark_look) & find("MAP::_BLIP_SET_TEXT_BY_HASH", g.mark_name)) (void)find("MAP::DOES_BLIP_EXIST", g.mark_there);
    (void)find("MAP::_BLIP_OVERRIDE_COLOUR", g.mark_colour); (void)find("MAP::BLIP_ADD_MODIFIER", g.mark_more); (void)find("MAP::BLIP_REMOVE_MODIFIER", g.mark_less);
    (void)find("ENTITY::GET_ENTITY_MODEL", g.model); (void)find("VEHICLE::GET_DISPLAY_NAME_FROM_VEHICLE_MODEL", g.title); (void)find("VISE::_GET_TEXT_LABEL", g.words); // without them it is "Car"
#ifndef OWN_CAR_TEST
    vise_target_image_info_v1 image{}; image.size = sizeof image;
    if (!host->target_image || host->target_image(host->ctx, &image) != VISE_OK || !image.base_address) all = false;
    else g.base = image.base_address;
#endif
    if (all) {
        vise_hook_desc_v1 d{};
        d.size = sizeof d; d.target_rva = kOrder; d.detour = reinterpret_cast<void*>(&on_order); d.original = reinterpret_cast<void**>(&g.order);
        d.expected = kOrderStart; d.expected_len = sizeof kOrderStart;
        g.hooked = hook::set(host, "ClearAir", d, &g.hook);
    }
    if (g.hooked) {
        vise_hook_desc_v1 d{};
        d.size = sizeof d; d.target_rva = kArea; d.detour = reinterpret_cast<void*>(&on_area); d.original = reinterpret_cast<void**>(&g.area);
        d.expected = kAreaStart; d.expected_len = sizeof kAreaStart;
        g.everywhere = hook::set(host, "ClearAir", d, &g.area_hook);
        d.target_rva = kMake; d.detour = reinterpret_cast<void*>(&on_make); d.original = reinterpret_cast<void**>(&g.make); d.expected = kMakeStart; d.expected_len = sizeof kMakeStart;
        g.making = hook::set(host, "ClearAir", d, &g.make_hook);
        if (!g.making) line("ClearAir: the call that makes a car cannot be listened to, its place decides whose it is");
        if (!g.everywhere) line("ClearAir: the phone's app keeps its own area for calling cars");
        g.search_of = reinterpret_cast<uint8_t* (*)(uint32_t)>(g.base + kSearchOf);
#ifdef OWN_CAR_TEST
        g.search_of = &test_record;
#endif
        const struct { uint64_t at; void* detour; void** original; const uint8_t* start; uint32_t len; const char* without; } more[] = {
            {kSearch, reinterpret_cast<void*>(&on_search), reinterpret_cast<void**>(&g.search_new), kSearchStart, sizeof kSearchStart, "ClearAir: the search for a car's place cannot be followed"},
            {kFound, reinterpret_cast<void*>(&on_found), reinterpret_cast<void**>(&g.found), kFoundStart, sizeof kFoundStart, "ClearAir: the search for a car's place cannot be answered"},
            {kSince, reinterpret_cast<void*>(&on_since), reinterpret_cast<void**>(&g.since), kSinceStart, sizeof kSinceStart, "ClearAir: the free calls stay counted"},
            {kUnlocked, reinterpret_cast<void*>(&on_unlocked), reinterpret_cast<void**>(&g.unlocked), kAreaStart, sizeof kAreaStart, "ClearAir: the free calls stay counted"},
            {kVolumes, reinterpret_cast<void*>(&on_volumes), reinterpret_cast<void**>(&g.volumes), kAreaStart, sizeof kAreaStart, "ClearAir: zones without deliveries stay"},
            {kEstates, reinterpret_cast<void*>(&on_estates), reinterpret_cast<void**>(&g.estates), kAreaStart, sizeof kAreaStart, "ClearAir: the old land's estates still count when a car is called"},
        };
        for (uint32_t i = 0; i < 6; ++i) {
            vise_hook_desc_v1 m{};
            m.size = sizeof m; m.target_rva = more[i].at; m.detour = more[i].detour; m.original = more[i].original; m.expected = more[i].start; m.expected_len = more[i].len;
            if (hook::set(host, "ClearAir", m, &g.more_hooks[i])) g.more |= 1u << i; else line(more[i].without);
        }
    }
    if (g.hooked && host->subscribe_event) {
        static constexpr char list[] = "clearair:list", hide[] = "clearair:hide", ride[] = "clearair:scooter";
        g.listing = host->subscribe_event(host->ctx, {list, sizeof list - 1}, &asked_list, nullptr, &g.on_list) == VISE_OK;
        g.hiding = host->subscribe_event(host->ctx, {hide, sizeof hide - 1}, &asked_hide, nullptr, &g.on_hide) == VISE_OK;
        g.riding = host->subscribe_event(host->ctx, {ride, sizeof ride - 1}, &asked_scooter, nullptr, &g.on_scooter) == VISE_OK;
        static constexpr char goes[] = "atlasvi:swap", back[] = "atlasvi:swapped";
        g.swapped = host->subscribe_event(host->ctx, {back, sizeof back - 1}, &ground_back, nullptr, &g.on_swapped) == VISE_OK;
        g.swaps = g.swapped && host->subscribe_event(host->ctx, {goes, sizeof goes - 1}, &ground_goes, nullptr, &g.on_swap) == VISE_OK;
    }
    line(g.hooked ? "ClearAir: the save's cars are looked after" : "ClearAir: the save's cars cannot be looked after in this game");
}
inline void end()
{
    if (g.hooked) (void)g.host->unregister_hook(g.host->ctx, g.hook);
    if (g.everywhere) (void)g.host->unregister_hook(g.host->ctx, g.area_hook);
    for (uint32_t i = 0; i < 6; ++i) if (g.more >> i & 1) (void)g.host->unregister_hook(g.host->ctx, g.more_hooks[i]);
    g.more = 0;
    if (g.making) (void)g.host->unregister_hook(g.host->ctx, g.make_hook);
    if (g.swaps) (void)g.host->unsubscribe_event(g.host->ctx, g.on_swap);
    if (g.swapped) (void)g.host->unsubscribe_event(g.host->ctx, g.on_swapped);
    if (g.listing) (void)g.host->unsubscribe_event(g.host->ctx, g.on_list);
    if (g.riding) (void)g.host->unsubscribe_event(g.host->ctx, g.on_scooter);
    if (g.hiding) (void)g.host->unsubscribe_event(g.host->ctx, g.on_hide);
    g.hooked = g.everywhere = g.listing = g.hiding = g.riding = g.making = g.swaps = g.swapped = false; g_active = false;
}
}
