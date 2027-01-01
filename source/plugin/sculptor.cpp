// sculptor.cpp: an island editor inside the game. This file reshapes the ground the game has loaded, while it runs; editor.inl is what one sees and works with.
//
// How: a ground tile's points lie in the game's own memory and once more on the graphics card (VODKA copies them there when the tile is loaded).
//  1. The points in memory are moved: height, the way the surface faces, and the ball around every group of triangles (else groups vanish at the edge of the view).
//  2. The card gets them again. The game has functions of its own that end in "these points are written now", and VODKA sends the bytes up again after each.
//     We call the first of them with an owner of our own that names our bytes and has nothing to write: it only runs through.
//     That happens between two pictures, for all changed tiles together: see "between two pictures" below.
// No file is changed. Tiles that leave memory and come back are the old ones again: they get the changes again as soon as they are seen.
//
// Orders come as the VISE event "sculpt:order", a line of words:  bump <x> <y> <radius> <height> | wave <x> <y> <radius> <height> <seconds> | reset | tiles <x> <y> <radius>
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define _CRT_SECURE_NO_WARNINGS
#include <climits>
#include <bit>
#include <queue>
#include <map>
#include <windows.h>
#include <wincodec.h>
#undef small
#include <immintrin.h>
#include <intrin.h>

#include <filesystem>
#include <functional>
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <condition_variable>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <deque>
#include <mutex>
#include <optional>
#include <memory>
#include <string>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "mountain.hpp"
#include "../include/vise.h"

#pragma comment(lib, "user32.lib")
#pragma comment(lib, "gdi32.lib")

namespace {
constexpr char kVersion[] = "1.15.0";
constexpr uint32_t kTitleStamp = 0x6AF783D4;                       // 1.0.2.1, the only build these places belong to
constexpr uint64_t kModules = 0x0764AA10, kObject = 0x04DA2360;    // the kinds of files; "is this file in memory?"
constexpr uint64_t kFill = 0x009B1CC0, kRoomFor = 0x00F83B20;      // writes the points of an edited copy; its first step, "is there room for them?"
constexpr uint8_t kRoomForStart[] = {0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x60, 0x01, 0x00, 0x00, 0x39, 0x51, 0x14};

struct Tile { uint64_t number; uint32_t name; float x, y, z; uint32_t kind = 2, inside = 0; float half = 32; }; // as in the list: where a 64 m tile stands. Kind 4: its far twin, one of four in a file (`inside` = its name there)
static_assert(129 * 129 + 4 * 132 == 17169); // the wide far pieces of the big maps
constexpr uint32_t kTwin = 4, kTilePoints = 65 * 65, kTwinPoints = 33 * 33 + 4 * 33, kFarPoints = 65 * 65 + 4 * 66, kWidePoints = 129 * 129 + 4 * 132, kStripPoints = 1792; // the twin: a point every 2 m and a skirt; seen from afar, and by the rays of the sun also from near
#pragma pack(push, 1)
struct TileRow { uint64_t number; uint32_t name; float x, y, z; };
#pragma pack(pop)
#pragma pack(push, 1)
struct TwinRow { uint64_t number; uint32_t name, inside; float x, y, z, half; };
#pragma pack(pop)
static_assert(sizeof(TileRow) == 24 && sizeof(TwinRow) == 32);

const vise_host_api_v1* g_host = nullptr; uint64_t g_base = 0; vise_handle_t g_tick{}, g_event{}, g_hook{}, g_hud{}, g_key{};
std::vector<Tile> g_tiles; std::unordered_map<int64_t, std::vector<uint32_t>> g_near; bool g_far_only = false; // tiles by 64 m field; far_only: a big map, its finest ground are twins 128 m wide and there are no near tiles
std::mutex g_orders_lock; std::vector<std::string> g_orders;

void log(const char* format, ...)
{
    char t[900]; va_list a; va_start(a, format); const int n = std::vsnprintf(t, sizeof t, format, a); va_end(a);
    if (n > 0) g_host->log(g_host->ctx, VISE_LOG_INFO, {t, static_cast<size_t>(std::min<int>(n, sizeof t - 1))});
}
template <class T> T& at(uint64_t rva) { return *reinterpret_cast<T*>(g_base + rva); }
template <class T> T get(const void* p, size_t off) { T v; std::memcpy(&v, static_cast<const uint8_t*>(p) + off, sizeof v); return v; }
template <class T> void put(void* p, size_t off, T v) { std::memcpy(static_cast<uint8_t*>(p) + off, &v, sizeof v); }

// ---- to the card ----
alignas(16) uint8_t g_owner[0x400], g_copy[0x100], g_bytes[0x80];
using RoomFor = uint64_t (*)(void* copy, uint32_t points);
RoomFor g_room_for = nullptr;
uint64_t room_for(void* copy, uint32_t points) { return copy == g_copy ? 1 : g_room_for(copy, points); }
void send_now(const void* from, size_t bytes)
{
    std::memset(g_owner, 0, sizeof g_owner); std::memset(g_copy, 0, sizeof g_copy); std::memset(g_bytes, 0, sizeof g_bytes);
    put<uint32_t>(g_bytes, 8, static_cast<uint32_t>(bytes)); put<uint16_t>(g_bytes, 0xC, 1); put<const void*>(g_bytes, 0x18, from); // so many things of one byte, there
    put<void*>(g_copy, 0x20, g_bytes); put<void*>(g_owner, 0x30, g_copy);
    reinterpret_cast<uint64_t (*)(void*, const void*, uint32_t, uint32_t)>(g_base + kFill)(g_owner, g_bytes, 0, 0);
}

// ---- the ground that light and shadows see ----
// Every tile has a second form for ray tracing, made when its file is loaded: the game orders it by a call of XboxBvhBuilder.dll, and VODKA makes it from the tile's points as they are in memory then.
// Without it a hollow stays under the shadow of the old ground. So we listen at that call (its place in the game's import table), keep the order for every tile of ours, and give it again when the points have moved.
constexpr uint64_t kOrderAt = 0x06793FA0, kBuildAt = 0x06793F88, kCopyAt = 0x06793F90; // where the game keeps the addresses of the two calls: a file's ready form, and what is built anew every picture
struct Geometry { uint32_t type, flags; uint64_t turn; uint32_t index_format, point_format, indices, points; uint64_t index_at, points_at, step; };
struct Order { uint64_t to; uint32_t type, flags, count, layout; uint64_t geometry, from, scratch; };
static_assert(sizeof(Geometry) == 56 && sizeof(Order) == 48);
constexpr uint32_t kFormParts = 5; // ground with rock on it has a part more for each kind of rock, and all of them are in one form
struct Kept { Order order; Geometry geometry[kFormParts]; uint64_t cpu; };
using OrderFn = int32_t (*)(void* self, void* list, uint32_t count, const Order* orders, const uint64_t* cpu); using BuildFn = void (*)(void* self, void* list, uint32_t count, const void* orders);
OrderFn g_order = nullptr; BuildFn g_build = nullptr; std::mutex g_kept_lock; std::unordered_map<uint64_t, Kept> g_kept; struct Again { uint64_t light, points[kFormParts]; uint32_t picture; }; std::vector<Again> g_again; std::atomic<uint32_t> g_pictures{0}; /* forms that are to be made once more; `points`: of these points in our buffer, since that picture, and not of the ones on the card */ std::atomic<uint32_t> g_kept_seen{0}, g_again_given{0}, g_again_unknown{0};
std::atomic<uint32_t> g_forms_at{0}; // the last picture in which the game made forms
bool careful(void* to, const void* from, size_t n) { __try { std::memcpy(to, from, n); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
std::unordered_map<uint64_t, uint64_t> g_kept_by_form; // which points a form is made of: an address the game uses for another form is forgotten
std::unordered_map<uint64_t, uint64_t> g_kept_second; // the points of a form's other parts, and those of its first, under which it is kept
void keep(const Order& o, uint64_t cpu) // under g_kept_lock
{
    if (const auto f = g_kept_by_form.find(o.to); f != g_kept_by_form.end()) { const auto k = g_kept.find(f->second); if (k != g_kept.end() && k->second.order.to == o.to) g_kept.erase(k); g_kept_by_form.erase(f); }
    if (o.type != 1 || !o.count || o.count > kFormParts || o.layout != 0 || !o.geometry) return; Geometry g[kFormParts]{}; if (!careful(g, reinterpret_cast<const void*>(o.geometry), o.count * sizeof(Geometry))) return;
    for (uint32_t i = 0; i < o.count; ++i) if (const uint32_t n = g[i].points; g[i].type != 0 || (o.count > 1 ? n != g[0].points || (n != kTilePoints && n != kTwinPoints && n != kFarPoints && n != kWidePoints) : n != kTilePoints && n != kTwinPoints && n != kFarPoints && n != kWidePoints && n != kStripPoints)) return; // only what has as many points as our ground
    if (g_kept.size() > 20000) { g_kept.clear(); g_kept_by_form.clear(); g_kept_second.clear(); } g_kept_second.erase(g[0].points_at); Kept& k = g_kept[g[0].points_at]; k = {o, {}, cpu}; for (uint32_t i = 0; i < o.count; ++i) { k.geometry[i] = g[i]; if (i) g_kept_second[g[i].points_at] = g[0].points_at; } g_kept_by_form[o.to] = g[0].points_at; ++g_kept_seen;
}
// for finding out: every form made so far, by its address, and who stands at a place
struct Seen { char by; uint32_t count, flags; Geometry g; float head[8]; uint64_t copy_of; };
std::unordered_map<uint64_t, Seen> g_seen; std::array<std::atomic<uint32_t>, 6> g_heard{}; std::atomic<bool> g_who{false}, g_noting{false}; float g_who_x = 0, g_who_y = 0; std::vector<std::string> g_who_says; // under g_kept_lock
void note(char by, uint64_t to, uint32_t type, uint32_t flags, uint32_t count, uint64_t geometry)
{
    if (!g_noting || type != 1 || !count || !geometry) return; // only after the first order "who": some forms are made of points that only the card has, and every look at those is a caught fault
    Seen q{by, count, flags, {}, {}, 0}; if (!careful(&q.g, reinterpret_cast<const void*>(geometry), sizeof q.g)) return;
    if (q.g.points_at > 0x10000) careful(q.head, reinterpret_cast<const void*>(q.g.points_at - 32), 32);
    std::lock_guard l(g_kept_lock); if (g_seen.size() > 400000) g_seen.clear(); g_seen[to] = q;
}
void who(const uint8_t* d) // a build order of the whole picture: which forms stand near the place that was asked for?
{
    struct { uint32_t type, flags, count, layout; uint64_t at_; } in; std::memcpy(&in, d + 8, sizeof in); if (in.type != 0 || in.layout != 0 || !in.count || in.count > 400000) return;
    char t[500]; std::vector<std::string> say; std::vector<std::array<float, 16>> all(in.count); if (!careful(all.data(), reinterpret_cast<const void*>(in.at_), 64ull * in.count)) { say.push_back("the list cannot be read"); }
    else {
        std::snprintf(t, sizeof t, "%u forms in the picture", in.count); say.push_back(t); std::vector<std::pair<float, uint32_t>> o;
        for (uint32_t i = 0; i < in.count; ++i) { const auto& m = all[i]; o.push_back({std::hypot(m[3] - g_who_x, m[7] - g_who_y), i}); } std::sort(o.begin(), o.end());
        std::lock_guard l(g_kept_lock);
        for (size_t k = 0; k < o.size() && k < 40; ++k) {
            const auto& m = all[o[k].second]; uint32_t w[4]; std::memcpy(w, &m[12], 16); const uint64_t at_ = w[2] | static_cast<uint64_t>(w[3]) << 32; const auto f = g_seen.find(at_); const uint64_t copy = f != g_seen.end() ? f->second.copy_of : 0; const auto h = copy ? g_seen.find(copy) : f;
            int n = std::snprintf(t, sizeof t, "at %.1f %.1f %.1f size %.3f %.3f %.3f id %x mask %x flags %x form %llx ", m[3], m[7], m[11], m[0], m[5], m[10], w[0] & 0xFFFFFF, w[0] >> 24, w[1] >> 24, at_);
            if (h == g_seen.end()) std::snprintf(t + n, sizeof t - static_cast<size_t>(n), "not seen being made"); else { const Seen& q = h->second; std::snprintf(t + n, sizeof t - static_cast<size_t>(n), "by %c%s, %u parts, %u indices, %u points at %llx, formats %u %u, step %llx, turn %llx, head %.2f %.2f %.2f", q.by, copy ? " (a copy)" : "", q.count, q.g.indices, q.g.points, q.g.points_at, q.g.index_format, q.g.point_format, q.g.step, q.g.turn, q.head[0], q.head[1], q.head[2]); }
            say.push_back(t);
        }
    }
    std::lock_guard l(g_kept_lock); g_who_says = std::move(say); g_who = false;
}
int32_t order_heard(void* self, void* list, uint32_t count, const Order* o, const uint64_t* cpu)
{
    ++g_heard[0]; g_heard[1] += count;
    for (uint32_t i = 0; i < count && i < 4096; ++i) {
        note('R', o[i].to, o[i].type, o[i].flags, o[i].count, o[i].geometry);
        std::lock_guard l(g_kept_lock); keep(o[i], cpu ? cpu[i] : 0);
    }
    return g_order(self, list, count, o, cpu);
}
void form_again(uint64_t light, uint64_t points = 0) // under g_kept_lock
{
    uint32_t part = 0; if (const auto s = g_kept_second.find(light); s != g_kept_second.end()) if (const auto k = g_kept.find(s->second); k != g_kept.end()) for (uint32_t i = 1; i < k->second.order.count; ++i) if (k->second.geometry[i].points_at == light) { light = s->second; part = i; break; } // all parts of a piece are one form: it is made once
    for (Again& a : g_again) if (a.light == light) { a.points[part] = points; a.picture = g_pictures; return; } Again n{light, {}, g_pictures}; n.points[part] = points; g_again.push_back(n);
}
void forms_now(void* self, void* list) // the forms that wait are made again, given as "make it from the file" orders: those bring their own work space
{
    static thread_local std::vector<Kept> k; k.clear();
    { std::lock_guard l(g_kept_lock); size_t card = 0, stay = 0; for (const Again& a : g_again) { if (std::all_of(a.points, a.points + kFormParts, [](uint64_t p) { return !p; }) && ++card > 16) { g_again[stay++] = a; continue; } // all that belong to this picture; of the others sixteen at a time
            const auto f = g_kept.find(a.light); if (f == g_kept.end()) { ++g_again_unknown; continue; } k.push_back(f->second); for (uint32_t i = 0; i < kFormParts; ++i) if (a.points[i] && g_pictures - a.picture < 5) k.back().geometry[i].points_at = a.points[i]; /* later its place in our buffer has other points */ } g_again.resize(stay); }
    constexpr size_t Most = 16; Order o[Most]; uint64_t cpu[Most];
    for (size_t at_ = 0; at_ < k.size(); at_ += Most) { const uint32_t n = static_cast<uint32_t>(std::min(Most, k.size() - at_)); for (uint32_t i = 0; i < n; ++i) { Kept& q = k[at_ + i]; o[i] = q.order; o[i].geometry = reinterpret_cast<uint64_t>(q.geometry); o[i].from = o[i].scratch = 0; cpu[i] = q.cpu; } g_order(self, list, n, o, cpu); g_again_given += n; }
}
void build_heard(void* self, void* list, uint32_t count, const void* orders)
{
    ++g_heard[2]; g_heard[3] += count;
    for (uint32_t i = 0; i < count && i < 4096; ++i) { const uint8_t* const d = static_cast<const uint8_t*>(orders) + 80ull * i; Order q; std::memcpy(&q, d, sizeof q); if (q.type == 0) { if (g_who) who(d); } else { note('B', q.to, q.type, q.flags, q.count, q.geometry); std::lock_guard l(g_kept_lock); keep(q, 0); } }
    forms_now(self, list); g_forms_at = std::max<uint32_t>(1, g_pictures);
    g_build(self, list, count, orders);
}
using CopyFn = void (*)(void* self, void* list, uint64_t to, uint64_t from, uint32_t mode); CopyFn g_copy_form = nullptr;
void copy_heard(void* self, void* list, uint64_t to, uint64_t from, uint32_t mode)
{
    ++g_heard[4]; { std::lock_guard l(g_kept_lock); const auto f = g_seen.find(from); if (f != g_seen.end()) { Seen q = f->second; if (!q.copy_of) q.copy_of = 0; g_seen[to] = q; }
        if (const auto p = g_kept_by_form.find(from); p != g_kept_by_form.end()) { const uint64_t points = p->second; const auto k = g_kept.find(points); if (k != g_kept.end() && k->second.order.to == from) { k->second.order.to = to; g_kept_by_form.erase(p); g_kept_by_form[to] = points; } } }
    g_copy_form(self, list, to, from, mode);
}
bool swap_import(uint64_t rva, void* now_, void** was)
{
    void** const p = &at<void*>(rva); DWORD old = 0; if (!VirtualProtect(p, 8, PAGE_READWRITE, &old)) return false;
    if (was) *was = *p; InterlockedExchangePointer(p, now_); VirtualProtect(p, 8, old, &old); return true;
}
void light_again(uint64_t p) // the tile whose points lie here (the card's address) has changed
{
    std::lock_guard l(g_kept_lock); form_again(p);
}

// ---- between two pictures ----
// VODKA lays what it is sent over the old points on the card at once, on a way of its own that waits for nothing. Sent while a picture is being drawn, one step of that picture still sees
// the old ground and the next one the new: the ground under the brush flickered. So what has changed is only noted here, and goes out where the game's render thread begins a picture; tiles that
// belong together go together, else there would be a step in the land for one picture.
constexpr uint64_t kNewPicture = 0x02484180; constexpr uint8_t kNewPictureStart[] = {0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30};
struct Out { const uint8_t* from; size_t bytes; uint64_t light; const uint8_t* where = nullptr; uint32_t points = 0; int32_t place = 0; int up = 0; uint64_t to = 0; }; // to: the card's address of the bytes when they were given up here: another one there later = their piece has left memory meanwhile. light: the form that light and shadows see is made of these points; 0 = no form is. where: here the game keeps the card's address of these bytes. For the ground also: how many points, where they begin, and which of their three numbers is the height
SRWLOCK g_points = SRWLOCK_INIT; bool g_writing = false; // held by who writes points, and by who reads them for the card
struct Writing { Writing() { AcquireSRWLockExclusive(&g_points); g_writing = true; } ~Writing() { if (g_writing) { g_writing = false; ReleaseSRWLockExclusive(&g_points); } } };
void writing_ends() { if (g_writing) { g_writing = false; ReleaseSRWLockExclusive(&g_points); } } // after a caught fault, which leaves no other way out
std::mutex g_out_lock; std::vector<Out> g_batch, g_out; std::atomic<bool> g_out_waits{false}, g_between{false}; std::atomic<uint32_t> g_handed{0}; bool g_hold = false; // hold: a set is being made
using NewPicture = uint64_t (*)(); NewPicture g_new_picture = nullptr;
bool there(const uint8_t* p, size_t n) { uint8_t b; for (size_t i = 0; i < n; i += 4096) if (!careful(&b, p + i, 1)) return false; return n && careful(&b, p + n - 1, 1); }
bool hand_over(const Out& o) { __try { send_now(o.from, o.bytes); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
void hand_all(std::vector<Out>& l)
{
    for (size_t i = 0; i < l.size(); ++i) { bool later = false; for (size_t j = i + 1; j < l.size() && j < i + 400 && !later; ++j) later = l[j].from == l[i].from; if (later || !there(l[i].from, l[i].bytes) || !hand_over(l[i])) continue; ++g_handed; if (l[i].light) light_again(l[i].light); }
    l.clear();
}

// ---- in step with the picture ----
// That way of VODKA's looks at no picture: the card may still be drawing the one before. A hill that was just lowered lay in the shadow of the old one for one picture: black. So the new points are laid out in a
// buffer of ours, and the first list of orders of the new picture copies them to the card, the same list that draws: everything drawn before sees the old ground, everything after it the new one.
// The forms for light are made beside the drawing, on another queue of the card, which may run ahead. Nobody sees that, as long as no form stands above ground that may be drawn: so a form is made
// of the lowest of the last few grounds at every point, out of our buffer, until the ground has rested for so many pictures.
constexpr size_t kLane = 96u << 20, kCopySlot = 62, kKindSlot = 8; constexpr uint32_t kLanePictures = 8; // the buffer; "copy so many bytes from here to there" and "which kind are you" in the game's lists of orders; after so many pictures the card has read a place
constexpr uint64_t kOpenList = 0x188430, kOwnStore = 0x2484248; constexpr size_t kContext = 0x12A8, kLists = 0x12780, kList = 0x127C8; // where the game's render thread keeps the list it draws with, and what opens one
struct Laid1 { size_t from, to; uint32_t picture; }; struct Older { uint32_t until; std::vector<float> z; }; struct OnCard { Out q{}; uint64_t to = 0; uint32_t picture = 0; std::vector<uint8_t> is; std::vector<float> z; std::deque<Older> was; bool rests = true; }; // a tile's ground as the card got it last, and the ones before
std::unordered_map<const uint8_t*, OnCard> g_on_card; uint32_t g_moving = 0; // moving: so many of them do not rest yet
uint8_t* g_lane = nullptr; std::deque<Laid1> g_laid; std::vector<Out> g_wait_step, g_after; uint32_t g_step_last = 0; // all these are the render thread's own
std::atomic<uint32_t> g_step_how{1}, g_back{2}, g_step_sets{0}, g_step_copies{0}, g_step_lows{0}, g_step_gone{0}, g_step_failed{0}; // back: how many pictures an older ground still counts for the light
constexpr size_t kHead = 32; // before the points: where they begin and how long their steps are, which is all a form needs to know
uint8_t* own_store() // what belongs to this thread alone. The game asks for the first of these, as every program may, but here the port is the program and the game is a part of it: so the port has put a call of a helper there that knows which one is the game's. We ask the same helper
{
    const uint8_t* const p = reinterpret_cast<const uint8_t*>(g_base + kOwnStore); constexpr uint8_t plain[] = {0x65, 0x48, 0x8B, 0x04, 0x25, 0x58, 0, 0, 0}; uint8_t** a = nullptr;
    if (*p == 0xE8) a = reinterpret_cast<uint8_t** (*)()>(reinterpret_cast<uint64_t>(p) + 5 + static_cast<uint64_t>(static_cast<int64_t>(get<int32_t>(p, 1))))(); else if (!std::memcmp(p, plain, sizeof plain)) a = reinterpret_cast<uint8_t**>(__readgsqword(0x58)); return a ? *a : nullptr;
}
void* open_list()
{
    __try { uint8_t* const own = own_store(); if (!own) return nullptr; uint8_t* const c = get<uint8_t*>(own, kContext); if (!c) return nullptr; void* l = get<void*>(c, kList); if (!l) { reinterpret_cast<void (*)(void*)>(g_base + kOpenList)(c + kLists); l = get<void*>(c, kList); }
        if (!l || (*reinterpret_cast<uint32_t (***)(void*)>(l))[kKindSlot](l) != 0) return nullptr; return l; } __except (EXCEPTION_EXECUTE_HANDLER) { return nullptr; } // 0: a list that draws
}
void* (*g_list)() = &open_list;
bool copy_by_list(void* list, uint64_t to, const uint8_t* from, size_t n) { __try { (*reinterpret_cast<void (***)(void*, uint64_t, uint64_t, uint64_t, uint32_t)>(list))[kCopySlot](list, to, reinterpret_cast<uint64_t>(from), n, 0); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { return false; } }
size_t round_up(size_t n) { return (n + 255) & ~size_t{255}; }
size_t low_size(const Out& q) { return q.points && q.light && q.place >= static_cast<int32_t>(kHead) ? kHead + 8ull * q.points : 0; }
uint64_t height_to(uint64_t v, int up, uint64_t c) { return up == 2 ? (v & 0x0000FFFFFFFFFFFFull) | c << 48 : up == 0 ? (v & ~0xFFFFFF00ull) | c << 8 : (v & ~0x0000FFFF000000FFull) | (c & 0xFF) | (c >> 8) << 32; }
uint32_t height_in(uint64_t v, int up) { return static_cast<uint32_t>(up == 2 ? v >> 48 : up == 0 ? v >> 8 & 0xFFFFFF : (v & 0xFF) | (v >> 32 & 0xFFFF) << 8); }
void heights_in(const uint8_t* b, uint32_t n, int up, float* z) // b: the head, then the points
{
    const float from = get<float>(b, 4 * static_cast<size_t>(up)), step = get<float>(b, 16 + 4 * static_cast<size_t>(up)); const __m128 f = _mm_set1_ps(from), s = _mm_set1_ps(step); uint32_t i = 0; b += kHead;
    for (; i + 4 <= n; i += 4) { const __m128 p = _mm_loadu_ps(reinterpret_cast<const float*>(b + 8ull * i)), q = _mm_loadu_ps(reinterpret_cast<const float*>(b + 8ull * i + 16)); const __m128i lo = _mm_castps_si128(_mm_shuffle_ps(p, q, 0x88)), hi = _mm_castps_si128(_mm_shuffle_ps(p, q, 0xDD));
        const __m128i c = up == 2 ? _mm_srli_epi32(hi, 16) : up == 0 ? _mm_srli_epi32(lo, 8) : _mm_or_si128(_mm_and_si128(lo, _mm_set1_epi32(0xFF)), _mm_slli_epi32(_mm_and_si128(hi, _mm_set1_epi32(0xFFFF)), 8)); _mm_storeu_ps(z + i, _mm_add_ps(f, _mm_mul_ps(_mm_cvtepi32_ps(c), s))); }
    for (; i < n; ++i) z[i] = from + static_cast<float>(height_in(get<uint64_t>(b, 8ull * i), up)) * step;
}
bool lowest(OnCard& c, uint8_t* low) // of the ground now and the ones that still count: false = that is the ground now
{
    while (!c.was.empty() && g_pictures - c.was.front().until >= g_back) c.was.pop_front(); if (c.was.empty()) return false;
    const uint32_t n = c.q.points; const size_t up = static_cast<size_t>(c.q.up); static std::vector<float> z; z = c.z; for (const Older& o : c.was) for (uint32_t i = 0; i < n; ++i) z[i] = std::min(z[i], o.z[i]);
    float deep = 0, lo = 9e9f, hi = -9e9f; for (uint32_t i = 0; i < n; ++i) { deep = std::max(deep, c.z[i] - z[i]); lo = std::min(lo, z[i]); hi = std::max(hi, z[i]); } if (deep <= 2 * get<float>(c.is.data(), 16 + 4 * up) + .001f) return false;
    const float top = c.q.up == 2 ? 65535.f : 16777215.f, d = std::max((hi - lo) / top, 1e-7f); std::memcpy(low, c.is.data(), kHead); put<float>(low, 4 * up, lo); put<float>(low, 16 + 4 * up, d);
    for (uint32_t i = 0; i < n; ++i) put<uint64_t>(low, kHead + 8ull * i, height_to(get<uint64_t>(c.is.data(), kHead + 8ull * i), c.q.up, static_cast<uint32_t>(std::clamp((z[i] - lo) / d, 0.f, top)))); return true;
}
bool lane_room(size_t need, size_t* at_) // a place for a whole set that no picture reads any more
{
    while (!g_laid.empty() && g_pictures - g_laid.front().picture >= kLanePictures) g_laid.pop_front(); if (need > kLane) return false; if (g_laid.empty()) { *at_ = 0; return true; }
    const size_t tail = g_laid.front().from, head = g_laid.back().to; if (head > tail) { if (kLane - head >= need) { *at_ = head; return true; } *at_ = 0; return tail > need; } *at_ = head; return tail - head > need;
}
int in_step(std::vector<Out>& l) // 1: they go with this picture. 0: they cannot, the old way. -1: no room yet, so with a later picture
{
    if (!g_step_how) return 0; size_t need = 0, lows = 0, rest = 0, at_ = 0; for (size_t i = 0; i < l.size(); ++i) { for (size_t j = i + 1; j < l.size() && j < i + 400 && l[i].bytes; ++j) if (l[j].from == l[i].from) l[i].bytes = 0; if (l[i].bytes && !l[i].where) return 0; need += round_up(l[i].bytes); if (l[i].bytes) lows += round_up(low_size(l[i])); }
    if (need > kLane / 2) return 0; if (g_moving) for (const auto& [own, c] : g_on_card) if (!c.rests) rest += round_up(low_size(c.q)); if (need + rest > kLane / 2) { for (auto& [own, c] : g_on_card) if (!c.rests) { c.rests = true; light_again(c.q.light); } g_moving = 0; rest = 0; } // too many at once: their forms follow from the card
    const bool look = g_back && need + lows + rest <= kLane / 2; need += rest + (look ? lows : 0); if (!g_lane && !(g_lane = static_cast<uint8_t*>(VirtualAlloc(nullptr, kLane, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)))) return 0; if (!lane_room(need, &at_)) return -1;
    void* const list = g_list(); { static int told = 0; if (const int now_ = list ? 1 : 2; told != now_) { told = now_; log("[Sculptor] changed ground goes %s", list ? "with the list the picture is drawn with" : "the old way: NO LIST of the game's to draw with"); } } if (!list) return 0; if (g_on_card.size() > 64 && g_pictures % 256 == 0) std::erase_if(g_on_card, [](const auto& c) { return c.second.rests && g_pictures - c.second.picture > 1200; });
    const size_t from = at_; const bool forms = g_forms_at && g_pictures - g_forms_at < 4; const auto form = [&](uint64_t light, const uint8_t* points) { std::lock_guard g(g_kept_lock); form_again(light, forms ? reinterpret_cast<uint64_t>(points) : 0); }; // no forms just now (no ray tracing, or a menu): later ones are made of what the card has then
    const auto light = [&](OnCard& c) -> const uint8_t* { const bool was = c.rests; const uint8_t* p = nullptr; c.rests = true; if (look && lowest(c, g_lane + at_)) { p = g_lane + at_ + kHead; at_ += round_up(low_size(c.q)); c.rests = false; ++g_step_lows; } g_moving += static_cast<uint32_t>(was) - static_cast<uint32_t>(c.rests); return p; };
    for (const Out& q : l) {
        uint64_t to = 0; uint8_t* const p = g_lane + at_; if (!q.bytes || !careful(&to, q.where, 8) || !to || (q.to && q.to != to) || !careful(p, q.from, q.bytes)) continue; at_ += round_up(q.bytes); if (!copy_by_list(list, to, p, q.bytes)) { ++g_step_failed; g_step_how = 0; return 0; } ++g_step_copies; if (!q.light) continue;
        const uint8_t* points = q.light >= to && q.light < to + q.bytes ? p + (q.light - to) : nullptr;
        if (const size_t n = low_size(q); n && points) { OnCard& c = g_on_card[q.from]; if (c.to != to || c.q.points != q.points || c.q.up != q.up) c.was.clear(); else if (g_back) c.was.push_back({g_pictures, std::move(c.z)}); c.q = q; c.to = to; c.picture = g_pictures; c.is.assign(points - kHead, points - kHead + n); c.z.resize(q.points); heights_in(points - kHead, q.points, q.up, c.z.data()); if (const uint8_t* const low = light(c)) points = low; }
        form(q.light, points); }
    if (g_moving) for (auto i = g_on_card.begin(); i != g_on_card.end();) { OnCard& c = i->second; uint64_t to = 0; if (c.rests || c.picture == g_pictures) { ++i; continue; } if (!careful(&to, c.q.where, 8) || to != c.to) { --g_moving; ++g_step_gone; i = g_on_card.erase(i); continue; } // its tile has left memory meanwhile
        const uint8_t* p = light(c); if (!p) { const size_t n = c.is.size(); std::memcpy(g_lane + at_, c.is.data(), n); p = g_lane + at_ + kHead; at_ += round_up(n); } form(c.q.light, p); ++i; } // the ground rests again: its form follows
    if (at_ > from) { g_laid.push_back({from, at_, g_pictures}); g_step_last = g_pictures; } g_step_sets += !l.empty(); l.clear(); return 1;
}
// The most that goes to the card with one picture. The port lays only so much aside for a picture that is not finished yet (256 MB, with the game's own pieces among it). Whoever sends more waits a whole second for every
// further piece, inside the very picture that would have to be finished first: hundreds of pieces of a mountain that came back at once stopped the game (2026-12-31). So what is more goes with the next pictures
constexpr size_t kAtOnce = 40u << 20;
std::vector<Out> first_of(std::vector<Out>& l) // what one picture can take, off the front of it
{
    size_t n = 0; for (size_t sum = 0; n < l.size() && (!n || sum + l[n].bytes <= kAtOnce); ++n) sum += l[n].bytes; std::vector<Out> o; if (n == l.size()) { o.swap(l); return o; }
    const auto to = l.begin() + static_cast<std::ptrdiff_t>(n); o.assign(l.begin(), to); l.erase(l.begin(), to); return o;
}
void go(std::vector<Out>& all) // what is ready at the start of a picture
{
    if (!g_wait_step.empty()) { g_wait_step.insert(g_wait_step.end(), all.begin(), all.end()); all.swap(g_wait_step); g_wait_step.clear(); } std::vector<Out> l = first_of(all);
    if (!l.empty() || g_moving) { const int how = in_step(l); if (how < 0) l.swap(g_wait_step); else if (!how) { for (const Out& q : l) if (const auto c = g_on_card.find(q.from); c != g_on_card.end()) { g_moving -= !c->second.rests; g_on_card.erase(c); } if (g_step_last && g_pictures - g_step_last < kLanePictures) g_after.insert(g_after.end(), l.begin(), l.end()); hand_all(l); } } l.clear(); g_wait_step.insert(g_wait_step.end(), all.begin(), all.end()); all.clear();
    if (!g_step_how && !g_on_card.empty()) { for (const auto& [own, c] : g_on_card) if (!c.rests) light_again(c.q.light); g_on_card.clear(); g_moving = 0; } // a list did not know our order: no more of this
    if (!g_after.empty() && g_pictures - g_step_last >= kLanePictures) { std::vector<Out> some = first_of(g_after); hand_all(some); } // these went past copies that were still on their way: once more, else the older ones would lie on top
    if (!g_wait_step.empty() || !g_after.empty() || g_moving) g_out_waits = true;
}
uint64_t new_picture() // the game's render thread, at the start of each of its pictures
{
    ++g_pictures; const uint64_t back = g_new_picture();
    if (g_out_waits) {
        const auto began = GetTickCount64(); bool mine = false; while (!(mine = TryAcquireSRWLockExclusive(&g_points) != 0) && GetTickCount64() - began < 12) Sleep(0); // never waits long for the one who writes
        if (mine) { static std::vector<Out> l; { std::lock_guard g(g_out_lock); l.swap(g_out); g_out_waits = false; } go(l); ReleaseSRWLockExclusive(&g_points); }
    }
    return back;
}
void send(std::initializer_list<Out> l) // these belong together
{
    std::vector<Out> o(l); if (!g_between) { hand_all(o); return; } for (Out& q : o) if (q.where && !careful(&q.to, q.where, 8)) q.to = 0;
    if (g_hold) { g_batch.insert(g_batch.end(), o.begin(), o.end()); return; }
    std::lock_guard g(g_out_lock); g_out.insert(g_out.end(), o.begin(), o.end()); g_out_waits = true;
}
void let_go() // a whole set is made: it goes with the next picture
{
    if (g_batch.empty()) return; std::lock_guard g(g_out_lock); g_out.insert(g_out.end(), g_batch.begin(), g_batch.end()); g_batch.clear(); g_out_waits = true;
}
void between_tick() // should no picture ever begin where we listen, everything goes out at once, as it did before
{
    static uint32_t seen = 0; static ULONGLONG since = 0; const uint32_t n = g_pictures; if (n != seen || !g_out_waits || !g_between) { seen = n; since = GetTickCount64(); return; }
    if (GetTickCount64() - since < 3000) return; g_between = false; log("[Sculptor] NO PICTURE BEGINS where we listen: the ground goes to the card at once"); const Writing w; std::vector<Out> l; { std::lock_guard g(g_out_lock); l.swap(g_out); g_out_waits = false; } hand_all(l);
}

// ---- the changes: metres up or down, one number a metre, in fields of 64 x 64 ----
using Field = std::array<float, 64 * 64>;
std::unordered_map<int64_t, Field> g_change; using PaintField = std::array<uint32_t, 64 * 64>; using PaintStroke = std::unordered_map<int64_t, PaintField>; PaintStroke g_paint, g_built_paint; // the paint on the ground: three weights and how much
int64_t key(int i, int j) { return static_cast<int64_t>(i) << 32 | static_cast<uint32_t>(j); }
int down(int v) { return v >= 0 ? v / 64 : -((63 - v) / 64); }
using Fields = std::unordered_map<int64_t, Field>; Fields g_fit; /* the ground that fits itself to houses, over the user's own land (fitted.inl) */ Fields g_built; // the changes that are built into the map's own pieces already: these get only what is new since then
float field_at(const Fields& all, int x, int y)
{
    const auto f = all.find(key(down(x), down(y)));
    return f == all.end() ? 0.0f : f->second[static_cast<size_t>((y & 63) * 64 + (x & 63))];
}
float change_at(int x, int y) { return field_at(g_change, x, y) + (g_fit.empty() ? 0.f : field_at(g_fit, x, y)); }
float smooth_at(const Fields& all, float x, float y)
{
    const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b);
    return (field_at(all, i, j) * (1 - u) + field_at(all, i + 1, j) * u) * (1 - v) + (field_at(all, i, j + 1) * (1 - u) + field_at(all, i + 1, j + 1) * u) * v;
}
float change(float x, float y) { return smooth_at(g_change, x, y) + (g_fit.empty() ? 0.f : smooth_at(g_fit, x, y)); }
float fresh_change(float x, float y) { return g_built.empty() ? change(x, y) : change(x, y) - smooth_at(g_built, x, y); } // what a piece as it was loaded still lacks
struct Fresh // the same for many points close together: it remembers which fields it has found, and a point on a whole metre needs one number, not four. Only for as long as nothing is added to the plan
{
    struct E { int64_t k = 0; bool any = false; const Field *c = nullptr, *f = nullptr, *b = nullptr; } e[512];
    std::array<float, 2> both(int x, int y) { const int i = down(x), j = down(y); const int64_t k = key(i, j); E& q = e[(i & 127) * 4 + (j & 3)]; if (!q.any || q.k != k) { const auto in = [k](const Fields& m) -> const Field* { const auto a = m.find(k); return a == m.end() ? nullptr : &a->second; }; q = {k, true, in(g_change), in(g_fit), in(g_built)}; } const size_t n = static_cast<size_t>((y & 63) * 64 + (x & 63)); return {(q.c ? (*q.c)[n] : 0.f) + (q.f ? (*q.f)[n] : 0.f), q.b ? (*q.b)[n] : 0.f}; } // the change of the land there: all of it, and what is built already
    float at(int x, int y) { const auto [all, built] = both(x, y); return all - built; }
    float operator()(float x, float y) { const float a = std::floor(x), b = std::floor(y), u = x - a, v = y - b; const int i = static_cast<int>(a), j = static_cast<int>(b); if (u == 0 && v == 0) return at(i, j); return (at(i, j) * (1 - u) + at(i + 1, j) * u) * (1 - v) + (at(i, j + 1) * (1 - u) + at(i + 1, j + 1) * u) * v; }
};

// ---- a tile in memory ----
constexpr int kAxes[3][3] = {{2, 1, 0}, {2, 0, 1}, {0, 1, 2}}; // which of x, y, z the three stored numbers are (24, 24 and 16 bits)
struct Part {
    uint8_t *points = nullptr, *groups = nullptr; const uint8_t* form = nullptr; uint32_t n = 0; int place = -1, facing = -1, mixed = -1, light = -1, near_ = -1, wide = -1, axes = 0; bool plain_facing = false, repaint = false, rock = false, tinted = false; int kind = -1, keep[2]{}, first = -1, first_keep[2]{}; uint8_t* paint = nullptr; float* covers = nullptr; std::vector<float> was_near, was_wide; // where the lists begin. rock: a part with rock among its grounds, kind: which rock, keep: the two grounds beside it (rock.inl), first: as it came out of its file. tinted: ground that shows rock (kind) itself until the map is saved. paint, covers: where the game keeps its paint, and how large its pictures lie (dress.inl)
    size_t point_bytes = 0, group_bytes = 0; uint64_t card = 0; const uint8_t *points_where = nullptr, *groups_where = nullptr; // `card`: the same points as the graphics card calls them (the shadow orders name this one)
    std::vector<float> was; std::vector<uint32_t> faced, was_mix, was_light; std::vector<uint8_t> was_groups; std::vector<uint32_t> was_corners; bool holed = false; std::array<uint8_t, 128> was_head{}; std::vector<uint64_t> was_place; std::vector<std::array<int8_t, 2>> places; // places: what the light of a point has from its place (light_over() in rock.inl)
    int ruled = -1; bool laid = false, high = false; // the pictures of the ground (know_rules(), lay_over() in rock.inl). ruled: does its file go by the builder's present rules? -1: not asked yet; laid: its pictures lie otherwise than in the file now; high: they lie as they do wherever the sea bed is far below
    std::array<uint8_t, 128> wrote{}; // the head as we left it: another one there = the tile was loaded afresh
};
struct Rest; // remembered.inl
struct Live { uint32_t slot = UINT32_MAX; uint8_t* model = nullptr; std::shared_ptr<Rest> rest; std::vector<Part> parts; float box[8]{}; bool changed = false, as_built = false; std::array<uint8_t, 128> head{}; }; // as_built: it came out of its file with everything in it already, nothing was written to it; head: how it began then
std::unordered_map<uint32_t, Live> g_live;

uint32_t slot_of(const Tile& t)
{
    void* const m = (&at<void*>(kModules))[t.kind];
    if (!m) return UINT32_MAX;
    const auto method = [&](size_t off) { return *reinterpret_cast<void**>(*reinterpret_cast<uint8_t**>(m) + off); };
    const bool wide = reinterpret_cast<bool (*)(void*)>(method(0xC8))(m);
    struct { uint32_t kind, pad; uint64_t number; } k{wide ? 4u : 3u, 0, wide ? t.number : t.name};
    uint32_t slot = UINT32_MAX; reinterpret_cast<void (*)(void*, uint32_t*, const void*)>(method(0x10))(m, &slot, &k);
    slot &= 0x3FFFFF; return slot == 0x3FFFFF ? UINT32_MAX : slot;
}
uint8_t* model_at(uint32_t slot, const Tile& t)
{
    const uint8_t* const m = static_cast<uint8_t*>((&at<void*>(kModules))[t.kind]); uint32_t file = get<uint32_t>(m, 8) + slot;
    if (!reinterpret_cast<bool (*)(uint32_t*)>(g_base + kObject)(&file)) return nullptr;
    uint8_t* const d = *reinterpret_cast<uint8_t**>(get<uint8_t*>(m, 0x38) + static_cast<size_t>(get<uint32_t>(m, 0x40)) * slot); if (t.kind != kTwin || !d) return d;
    const uint32_t* const names = get<uint32_t*>(d, 0x20); uint8_t* const* const all = get<uint8_t**>(d, 0x30); const uint32_t n = get<uint16_t>(d, 0x28); if (!names || !all || n > 64 || get<uint16_t>(d, 0x38) != n) return nullptr;
    for (uint32_t i = 0; i < n; ++i) if (names[i] == t.inside) return all[i]; return nullptr;
}
bool read_parts(uint8_t* d, std::vector<Part>& out)
{
    out.clear();
    for (int lod = 0; lod < 4; ++lod) {
        const uint8_t* const l = get<uint8_t*>(d, 0x50 + 8 * static_cast<size_t>(lod)); if (!l) continue;
        uint8_t** const models = get<uint8_t**>(l, 0); const uint32_t count = get<uint16_t>(l, 8);
        for (uint32_t i = 0; i < count; ++i) {
            const uint8_t* const m = models[i]; uint8_t** const geos = get<uint8_t**>(m, 8); const uint32_t parts = get<uint16_t>(m, 0x10);
            const uint8_t* const book = get<uint8_t*>(d, 0x10); uint8_t* const* const paints = book ? get<uint8_t* const*>(book, 0x10) : nullptr; const uint16_t* const which = get<uint16_t*>(m, 0x20); const uint8_t* const sizes = get<uint8_t*>(d, 0xB0); float* const covers = sizes ? get<float*>(sizes, 0) : nullptr;
            for (uint32_t k = 0; k < parts; ++k) {
                const uint8_t* const g = geos[k]; const uint8_t* const vb = get<uint8_t*>(g, 8); const uint8_t* const desc = get<uint8_t*>(g, 0x40);
                if (!vb || !desc) return false;
                const uint8_t* const ib = get<uint8_t*>(desc, 0); const uint8_t* const f = get<uint8_t*>(vb, 0x40); if (!ib || !f) return false;
                Part p; p.form = f; p.points = get<uint8_t*>(vb, 0x18); p.card = get<uint64_t>(vb, 0x38); p.points_where = vb + 0x38; p.groups_where = ib + 0x38; p.groups = get<uint8_t*>(ib, 0x18); p.n = get<uint32_t>(f, 0x138) >> 10; p.point_bytes = static_cast<size_t>(get<uint32_t>(vb, 8)) * (get<uint16_t>(vb, 0xC) & 0xFFF);
                if (!p.points || !p.groups || !p.n || p.n > 65535) return false;
                const uint32_t axes = get<uint32_t>(p.points, 108); if (axes > 2) return false;
                if (f[0xD0] != 8) return false; // places as plain numbers: a few tiles by the water, not in this test
                p.axes = static_cast<int>(axes); p.place = static_cast<int>(get<uint32_t>(f, 0));
                if (f[0xD0 + 4] == 4 && f[0x104 + 4] == 41) p.facing = static_cast<int>(get<uint32_t>(f, 16)); else if (f[0xD0 + 4] == 4 && f[0x104 + 4] == 24) { p.facing = static_cast<int>(get<uint32_t>(f, 16)); p.plain_facing = true; }
                if (f[0xD0 + 25] == 4 && f[0x104 + 25] == 28) p.mixed = static_cast<int>(get<uint32_t>(f, 4 * 25)); // how the four pictures of the ground are mixed
                if (f[0xD0 + 24] == 4 && f[0x104 + 24] == 28) p.light = static_cast<int>(get<uint32_t>(f, 4 * 24)); if (f[0xD0 + 28] == 8 && f[0x104 + 28] == 16) p.near_ = static_cast<int>(get<uint32_t>(f, 4 * 28)); if (f[0xD0 + 29] == 8 && f[0x104 + 29] == 16) p.wide = static_cast<int>(get<uint32_t>(f, 4 * 29)); // its light, and the two layouts of the pictures
                const uint32_t head = get<uint32_t>(p.groups, 0); if (head >> 28 != 8) return false;
                p.group_bytes = 12 + 16 * static_cast<size_t>(head & 0x7FFFFFFF); const uint32_t w = which ? which[k] : 0; if (paints && w < get<uint16_t>(book, 0x18)) { p.paint = paints[w]; if (covers && 4 * w + 4 <= get<uint16_t>(sizes, 8)) p.covers = covers + 4ull * w; }
                out.push_back(std::move(p));
            }
        }
    }
    return !out.empty();
}
struct V { float v[3]; };
void facing(uint32_t u, float* o, bool plain) // plain = x, y and z with 10 bits each; else the eight-sided map
{
    if (plain) { for (int k = 0; k < 3; ++k) o[k] = static_cast<float>((u >> 10 * k) & 1023) / 511.5f - 1; return; }
    float x = (u & 1023) / 511.5f - 1, y = ((u >> 10) & 1023) / 511.5f - 1; const float z = 1 - std::fabs(x) - std::fabs(y);
    if (z < 0) { const float a = (1 - std::fabs(y)) * (x >= 0 ? 1.f : -1.f), b = (1 - std::fabs(x)) * (y >= 0 ? 1.f : -1.f); x = a; y = b; }
    o[0] = x; o[1] = y; o[2] = z;
}
uint32_t faced(uint32_t u, float x, float y, float z, bool plain)
{
    if (plain) { const float n = std::max(1e-9f, std::sqrt(x * x + y * y + z * z)); const auto c = [&](float f) { return static_cast<uint32_t>(std::clamp(std::lround((f / n + 1) * 511.5f), 0l, 1023l)); }; return (u & 0xC0000000) | c(x) | c(y) << 10 | c(z) << 20; }
    const float s = std::max(1e-9f, std::fabs(x) + std::fabs(y) + std::fabs(z)); x /= s; y /= s;
    if (z < 0) { const float a = (1 - std::fabs(y)) * (x >= 0 ? 1.f : -1.f), b = (1 - std::fabs(x)) * (y >= 0 ? 1.f : -1.f); x = a; y = b; }
    const auto q = [](float f) { return static_cast<uint32_t>(std::clamp(std::lround((f + 1) * 511.5f), 0l, 1023l)); };
    return (u & 0xFFF00000) | q(x) | q(y) << 10;
}
uint16_t half_up(float v)
{
    uint16_t h = static_cast<uint16_t>(_mm_extract_epi16(_mm_cvtps_ph(_mm_set_ss(v), 0), 0));
    if (_mm_cvtss_f32(_mm_cvtph_ps(_mm_cvtsi32_si128(h))) < v) ++h;
    return h;
}
void unpack(const Part& p, const uint8_t* head, const uint64_t* q, std::vector<V>& P)
{
    const float* const lo = reinterpret_cast<const float*>(head + 96); const float* const sc = reinterpret_cast<const float*>(head + 112); const int* const ax = kAxes[p.axes]; P.resize(p.n);
    for (uint32_t i = 0; i < p.n; ++i) {
        const uint64_t w = q[i];
        P[i].v[ax[0]] = lo[0] + static_cast<float>((w >> 8) & 0xFFFFFF) * sc[0]; P[i].v[ax[1]] = lo[1] + static_cast<float>((w & 0xFF) | ((w >> 32) & 0xFFFF) << 8) * sc[1]; P[i].v[ax[2]] = lo[2] + static_cast<float>(w >> 48) * sc[2];
    }
}
void remember(Part& p)
{
    std::memcpy(p.was_head.data(), p.points, 128); p.was_place.resize(p.n); std::memcpy(p.was_place.data(), p.points + p.place, 8ull * p.n);
    if (p.facing >= 0) { p.faced.resize(p.n); std::memcpy(p.faced.data(), p.points + p.facing, 4ull * p.n); }
    if (p.mixed >= 0) { p.was_mix.resize(p.n); std::memcpy(p.was_mix.data(), p.points + p.mixed, 4ull * p.n); }
    if (p.light >= 0) { p.was_light.resize(p.n); std::memcpy(p.was_light.data(), p.points + p.light, 4ull * p.n); }
    p.was_groups.assign(p.groups, p.groups + p.group_bytes); p.wrote = p.was_head;
}
// ---- the mouths of tunnels ----
// The land is one height a place: at the mouth of a tunnel it jumps from the road's height to the hill's, and that step would stand across the opening like a curtain. So the triangles of the step are taken out there; the road's own pieces stand round the opening
struct Gate { float x = 0, y = 0, z = 0, nx = 1, ny = 0, half = 4; int way = 0; float s = 0; int round = 0, walk = 0; float tall = 7, fall = 0; }; // the middle of the mouth, the way into the hill, half as wide as the opening; how far along its road; fall: so much higher than here the road lies at the outer edge of its front
constexpr float kPorch = 2.9f, kBack = 1.5f; // so far a tunnel's front stands before the hill, and so far it reaches into it: the step of the land hides behind it. That one is as long as a square of the ground is from corner to corner, and on new maps those are 2 m big
std::vector<Gate> g_gates;
float into(const Gate& g, float x, float y) { return (x - g.x) * g.nx + (y - g.y) * g.ny; }
float beside(const Gate& g, float x, float y) { return std::fabs((x - g.x) * g.ny - (y - g.y) * g.nx); }
// From the edge of each piece of ground a hem hangs down, kHem long, so that no gap shows beside a coarser one. Where a tunnel with less land over it runs under such an edge, the hem hung into it like a curtain
struct Hem { float x = 0, y = 0, top = 0, half = 0; }; // a place in a tunnel (or in a room where tunnels meet) under the line between two pieces: how high its ceiling is, half its width
constexpr float kHem = 5, kPieceWide = 128; // the pieces one sees from near: so wide
std::vector<Hem> g_hems;
bool hem_near(const Hem& h, float x, float y, float half) { const float r = half + h.half + 3; return half > 60 && half < 65 && std::fabs(h.x - x) < r && std::fabs(h.y - y) < r; }
bool gate_near(float x, float y, float half) { return std::any_of(g_gates.begin(), g_gates.end(), [&](const Gate& g) { const float r = half + g.half + 8; return std::fabs(g.x - x) < r && std::fabs(g.y - y) < r; }) || std::any_of(g_hems.begin(), g_hems.end(), [&](const Hem& h) { return hem_near(h, x, y, half); }); }
bool hem_hangs_in(const float (&at_)[3][3]) // is this a triangle of a hem that reaches down into a tunnel? Two of its corners lie one over the other
{
    for (int k = 0; k < 3 && !g_hems.empty(); ++k) { const float *const a = at_[k], *const b = at_[(k + 1) % 3], *const c = at_[(k + 2) % 3]; if (std::fabs(a[0] - b[0]) + std::fabs(a[1] - b[1]) > .05f) continue; const float low = std::min({a[2], b[2], c[2]}), dx = c[0] - a[0], dy = c[1] - a[1], l = std::max(1e-3f, dx * dx + dy * dy);
        return std::any_of(g_hems.begin(), g_hems.end(), [&](const Hem& h) { const float t = std::clamp(((h.x - a[0]) * dx + (h.y - a[1]) * dy) / l, 0.f, 1.f); return low < h.top && std::hypot(a[0] + dx * t - h.x, a[1] + dy * t - h.y) < h.half + .3f; }); } return false;
}
size_t corner_bytes(const Part& p) { return 4 * static_cast<size_t>(get<uint32_t>(p.groups, 4)); }
bool mouth_takes(const float (&at_)[3][3]) // does a triangle with these corners stand across the mouth of a tunnel, or hang into one?
{
    if (hem_hangs_in(at_)) return true;
    for (const Gate& q : g_gates) { float lo = 9e9f, hi = -9e9f, side = 9e9f; for (const auto& a : at_) { const float d = into(q, a[0], a[1]); lo = std::min(lo, d); hi = std::max(hi, d); side = std::min(side, beside(q, a[0], a[1])); } if (lo <= 0 && hi > 0 && side < q.half) return true; } return false;
}
bool shut_mouth(const Tile& t, const std::vector<V>& P, const uint16_t* c) { float a[3][3]; for (int k = 0; k < 3; ++k) { a[k][0] = t.x + P[c[k]].v[0]; a[k][1] = t.y + P[c[k]].v[1]; a[k][2] = t.z + P[c[k]].v[2]; } return mouth_takes(a); }
void holes(Part& p, const Tile& t, const std::vector<V>& P) // a triangle that is taken out becomes a point: all three corners the same
{
    const bool near_ = gate_near(t.x, t.y, t.half); if (!near_ && !p.holed) return; const uint32_t groups = get<uint32_t>(p.groups, 0) & 0x7FFFFFFF, n = get<uint32_t>(p.groups, 4), refs_n = get<uint32_t>(p.groups, 8); uint32_t* const w = reinterpret_cast<uint32_t*>(p.groups + p.group_bytes); const uint16_t* const refs = reinterpret_cast<const uint16_t*>(w + n);
    if (p.was_corners.empty()) p.was_corners.assign(w, w + n); if (p.was_corners.size() != n) return; p.holed = true;
    for (uint32_t i = 0; i < n; ++i) {
        const uint32_t v = p.was_corners[i], g = v >> 21; w[i] = v; if (!near_ || g >= groups) continue; const uint32_t first = get<uint32_t>(p.groups + 12 + 16ull * g, 4) & 0xFFFF; float at_[3][3]; bool good = true; for (int k = 0; k < 3 && good; ++k) { const uint32_t r = first + (v >> 7 * k & 127); good = r < refs_n && refs[r] < p.n; if (good) { at_[k][0] = t.x + P[refs[r]].v[0]; at_[k][1] = t.y + P[refs[r]].v[1]; at_[k][2] = t.z + P[refs[r]].v[2]; } } if (!good) continue;
        if (mouth_takes(at_)) w[i] = (v & 127) * 0x4081u | g << 21;
    }
}
void balls(Part& p, const std::vector<V>& P)
{
    // the ball around every group of triangles; the bits that say "facing away, skip it" are switched off
    const uint32_t groups = get<uint32_t>(p.groups, 0) & 0x7FFFFFFF, triangles = get<uint32_t>(p.groups, 4); const uint16_t* const refs = reinterpret_cast<const uint16_t*>(p.groups + p.group_bytes + 4ull * triangles);
    for (uint32_t g = 0; g < groups; ++g) {
        uint32_t w[4]; std::memcpy(w, p.was_groups.data() + 12 + 16ull * g, 16); const uint32_t first = w[1] & 0xFFFF, n = (w[0] & 0x7F) + 1; float lo[3] = {9e9f, 9e9f, 9e9f}, hi[3] = {-9e9f, -9e9f, -9e9f};
        for (uint32_t i = 0; i < n; ++i) for (int k = 0; k < 3; ++k) { const float v = P[refs[first + i]].v[k]; lo[k] = std::min(lo[k], v); hi[k] = std::max(hi[k], v); }
        int cell[3]; uint32_t e = 0; float s = 16;
        for (;; ++e, s /= 2) { bool fits = true; for (int k = 0; k < 3; ++k) { cell[k] = static_cast<int>(std::floor((lo[k] + hi[k]) / 2 * s)); fits &= cell[k] >= -2048 && cell[k] <= 2047; } if (fits || e == 15) break; }
        float r = 0; for (uint32_t i = 0; i < n; ++i) { float d = 0; for (int k = 0; k < 3; ++k) { const float v = P[refs[first + i]].v[k] - (static_cast<float>(cell[k]) + .5f) / s; d += v * v; } r = std::max(r, d); }
        w[0] = (w[0] & 0xFFFF) | static_cast<uint32_t>(half_up(std::sqrt(r) + .004f)) << 16; w[2] = static_cast<uint32_t>(cell[0] + 2048) | static_cast<uint32_t>(cell[1] + 2048) << 12 | e << 28; w[3] = static_cast<uint32_t>(cell[2] + 2048);
        std::memcpy(p.groups + 12 + 16ull * g, w, 16);
    }
}
int up_in(const Part& p) { const int* const ax = kAxes[p.axes]; return ax[0] == 2 ? 0 : ax[1] == 2 ? 1 : 2; } // which of the three numbers of a point is its height
#include "lowered.inl"
bool same_shape(const Part& a, const Part& b) // two parts of a piece as they were loaded: the same points, faces and groups?
{
    return a.n == b.n && a.axes == b.axes && a.place == b.place && a.facing == b.facing && a.plain_facing == b.plain_facing && a.group_bytes == b.group_bytes && a.was_place == b.was_place && a.faced == b.faced && a.was_groups == b.was_groups && std::memcmp(a.was_head.data() + 96, b.was_head.data() + 96, 32) == 0;
}
uint32_t with_moss(uint32_t own, int x, int y, const Part& p, const Tile& t); // paint as it shows: rock.inl
int step_of(const Part& p, const Tile& t); bool goes_down(const Tile& t); // rock.inl, lowered.inl
void bend(Part& p, const Tile& t, float* zlo, float* zhi, const Part* first = nullptr) // first: the piece's first part, which was bent just now
{
    static thread_local std::vector<V> P; static thread_local std::vector<uint64_t> q;
    if (first && p.rock && P.size() == p.n && same_shape(p, *first)) { // a rock has all the points of the ground beside it
        std::memcpy(p.points + p.place, first->points + p.place, 8ull * p.n); std::memcpy(p.points + 96, first->points + 96, 32); if (p.facing >= 0) std::memcpy(p.points + p.facing, first->points + p.facing, 4ull * p.n); p.repaint = false; holes(p, t, P); std::memcpy(p.groups, first->groups, p.group_bytes); std::memcpy(p.wrote.data(), p.points, 128); return;
    }
    unpack(p, p.was_head.data(), p.was_place.data(), P); q = p.was_place;
    Fresh fresh; const int kz = up_in(p); float a = 9e9f, b = -9e9f;
    for (V& v : P) { v.v[2] += fresh(t.x + v.v[0], t.y + v.v[1]) - down_at(v); a = std::min(a, v.v[2]); b = std::max(b, v.v[2]); }
    // Heights in steps that are a power of two, and the points at the edge on whole 64ths of a metre, as the builder keeps them (grid.cpp): then the piece beside this one has the same heights there. Not in a piece of an older builder: its neighbours have other ones
    const float was_step = get<float>(p.was_head.data(), 112 + 4 * static_cast<size_t>(kz)); int pow_ = 0; const bool even = kz == 2 && std::frexp(was_step, &pow_) == .5f && was_step >= 1.f / 2048;
    if (even) { float w = 9e9f, e = -9e9f, s_ = 9e9f, n_ = -9e9f; for (const V& v : P) w = std::min(w, v.v[0]), e = std::max(e, v.v[0]), s_ = std::min(s_, v.v[1]), n_ = std::max(n_, v.v[1]); a = 9e9f; b = -9e9f; for (V& v : P) { if (v.v[0] - w < .01f || e - v.v[0] < .01f || v.v[1] - s_ < .01f || n_ - v.v[1] < .01f) v.v[2] = std::floor(v.v[2] * 64 + .5f) / 64; a = std::min(a, v.v[2]); b = std::max(b, v.v[2]); } }
    const float top = kz == 2 ? 65535.f : 16777215.f; float step = std::max((b - a) / top, 1e-7f); if (even) { step = 1.f / 2048; while (b - std::floor(a / step) * step > step * top) step *= 2; a = std::floor(a / step) * step; }
    for (uint32_t i = 0; i < p.n; ++i) {
        const uint64_t c = static_cast<uint64_t>(std::clamp(std::floor((static_cast<double>(P[i].v[2]) - a) / step + .5), 0., static_cast<double>(top)));
        q[i] = height_to(q[i], kz, c);
        P[i].v[2] = a + static_cast<float>(c) * step;
    }
    std::memcpy(p.points + p.place, q.data(), 8ull * p.n); put<float>(p.points, 96 + 4 * static_cast<size_t>(kz), a); put<float>(p.points, 112 + 4 * static_cast<size_t>(kz), step);
    if (p.facing >= 0) {
        uint32_t* const f = reinterpret_cast<uint32_t*>(p.points + p.facing); const float st = static_cast<float>(goes_down(t) ? std::max(1, step_of(p, t)) : std::clamp(step_of(p, t), 1, 3)); // one square of its own net to each side, as the Save does it. With less the light of an old gully stayed where the land is flat now
        for (uint32_t i = 0; i < p.n; ++i) {
            const float x = t.x + P[i].v[0], y = t.y + P[i].v[1], gx = (fresh(x + st, y) - fresh(x - st, y)) / (2 * st), gy = (fresh(x, y + st) - fresh(x, y - st)) / (2 * st);
            if (gx == 0 && gy == 0) { f[i] = p.faced[i]; continue; }
            float o[3]; facing(p.faced[i], o, p.plain_facing); f[i] = faced(p.faced[i], o[0] - gx * o[2], o[1] - gy * o[2], o[2], p.plain_facing);
        }
    }
    if (p.rock) p.repaint = false; /* its mixture means other grounds: rock.inl makes it */ else if (p.mixed >= 0 && (t.kind == kTwin || p.n == kTilePoints) && /* far pieces of new maps carry their paint in their points too */ (p.repaint || !g_paint.empty())) { // the paint
        uint32_t* const m = reinterpret_cast<uint32_t*>(p.points + p.mixed); p.repaint = false; int64_t have = INT64_MIN; const PaintField *f = nullptr, *built_ = nullptr;
        for (uint32_t i = 0; i < p.n; ++i) { const int x = static_cast<int>(std::lround(t.x + P[i].v[0])), y = static_cast<int>(std::lround(t.y + P[i].v[1])); const int64_t k = key(down(x), down(y)); if (k != have) { have = k; const auto g = g_paint.find(k); f = g == g_paint.end() ? nullptr : &g->second; const auto o_ = g_built_paint.find(k); built_ = o_ == g_built_paint.end() ? nullptr : &o_->second; } const uint32_t was = p.was_mix[i], own = f ? (*f)[static_cast<size_t>((y & 63) * 64 + (x & 63))] : 0, much = own >> 24; if (!much || (built_ && own == (*built_)[static_cast<size_t>((y & 63) * 64 + (x & 63))])) { m[i] = was; continue; } p.repaint = true; const uint32_t to = with_moss(own, x, y, p, t); uint32_t o = was & 0xFF000000; for (int c = 0; c < 24; c += 8) o |= (((was >> c) & 255) * (255 - much) + ((to >> c) & 255) * much + 127) / 255 << c; m[i] = o; }
    }
    holes(p, t, P); balls(p, P);
    std::memcpy(p.wrote.data(), p.points, 128); *zlo = std::min(*zlo, a); *zhi = std::max(*zhi, b);
}
struct Cost { uint32_t tiles = 0, points = 0; size_t bytes = 0; double work = 0, sent = 0; };
double now() { static const double f = [] { LARGE_INTEGER q; QueryPerformanceFrequency(&q); return 1000. / static_cast<double>(q.QuadPart); }(); LARGE_INTEGER c; QueryPerformanceCounter(&c); return static_cast<double>(c.QuadPart) * f; }
// Every model of a tile has a box of its own, inside of the big one. Blank ground says "flat, on the sea floor" there: raised land vanished as soon as that place deep below it was out of the picture. Only the heights are written; a box that does not look like one stays as it is
int inner_told(uint8_t* d, float lo, float hi)
{
    int n = 0; for (int lod = 0; lod < 4; ++lod) {
        const uint8_t* const l = get<uint8_t*>(d, 0x50 + 8 * static_cast<size_t>(lod)); if (!l) continue; uint8_t* const* const models = get<uint8_t* const*>(l, 0); if (!models) continue;
        for (uint32_t i = 0, count = get<uint16_t>(l, 8); i < count; ++i) {
            const uint8_t* const m = models[i]; uint8_t* const b = m ? get<uint8_t*>(m, 0x18) : nullptr; if (!b) continue; const uint32_t parts = get<uint16_t>(m, 0x10), boxes = parts > 1 ? parts + 1 : 1; // with several parts: one box for all of them, then one for each
            for (uint32_t k = 0; k < boxes; ++k) { uint8_t* const q = b + 32ull * k; float v[8]; std::memcpy(v, q, 32); bool good = true; for (int e = 0; e < 3; ++e) good = good && std::isfinite(v[e]) && std::isfinite(v[4 + e]) && v[e] <= v[4 + e] && std::fabs(v[e]) < 1e5f && std::fabs(v[4 + e]) < 1e5f; if (!good) break; put<float>(q, 8, lo); put<float>(q, 24, hi); ++n; }
        }
    }
    return n;
}
#include "crew.inl"
#include "rock.inl"
#include "remembered.inl"
bool is_ground(const Tile& t, const std::vector<Part>& f) // a finest piece has one part, and more where the builder has put rock on it. A few tile names are worn by other things (bridge parts): they are left alone
{
    if (t.kind == kTwin) return true; return !f.empty() && f.size() <= kFormParts && std::all_of(f.begin(), f.end(), [](const Part& p) { return p.n == kTilePoints; }) && (f.size() == 1 || f[1].rock);
}
// false = the tile is not in memory, or built in a way this test does not know
std::unordered_map<int64_t, bool> g_same_field; // asked in this tick already
bool field_as_built(int64_t k, bool keep) // is this field of the plan just what is built into the map's pieces? One that is missing counts as empty
{
    if (keep) if (const auto c = g_same_field.find(k); c != g_same_field.end()) return c->second;
    const auto same = [k](const auto& a, const auto& b) { const auto i = a.find(k); const auto j = b.find(k); if (i == a.end() && j == b.end()) return true; if (i != a.end() && j != b.end()) return std::memcmp(i->second.data(), j->second.data(), sizeof i->second) == 0; const auto& f = i != a.end() ? i->second : j->second; return std::all_of(f.begin(), f.end(), [](auto v) { return v == 0; }); };
    const auto fit = g_fit.find(k); bool land; if (fit == g_fit.end()) land = same(g_change, g_built); else { const auto a = g_change.find(k); const auto b = g_built.find(k); land = true; for (size_t i = 0; i < fit->second.size() && land; ++i) land = (a == g_change.end() ? 0.f : a->second[i]) + fit->second[i] == (b == g_built.end() ? 0.f : b->second[i]); }
    const auto stone = [k](const StoneStroke& s) { const auto i = s.find(k); return i == s.end() ? nullptr : &i->second; }; const bool o = land && same(g_paint, g_built_paint) && (same(g_stone, g_built_stone) ? g_rock.kind == g_rock_built.kind || !stone(g_stone) || same_stone(stone(g_stone), stone(g_built_stone)) : same_stone(stone(g_stone), stone(g_built_stone))); if (keep) g_same_field[k] = o; return o;
}
bool all_as_built(const Tile& t, bool keep) // a piece as it was loaded needs nothing: most of them, once the map is built. The editor opens the view wide, and hundreds that were all worked through in one picture stopped the game for half a second
{
    const bool other_rock = g_rock.on != g_rock_built.on || (g_rock.on && (g_rock.steep != g_rock_built.steep || (g_rock.kind != g_rock_built.kind && g_rock_loose))); const float r = t.half + (goes_down(t) ? lower::kStep + 2 : 3); for (int j = down(static_cast<int>(std::floor(t.y - r))); j <= down(static_cast<int>(std::ceil(t.y + r))); ++j) for (int i = down(static_cast<int>(std::floor(t.x - r))); i <= down(static_cast<int>(std::ceil(t.x + r))); ++i) if (!field_as_built(key(i, j), keep) || (other_rock && g_change.count(key(i, j)))) return false; return true;
}
// A piece in three steps: is there something to do (the tick), the bending itself (any core), and the way to the card (the tick)
struct Bending { uint8_t* d; const Tile* t; Live* l; std::vector<Part> found; bool fresh, bad = false; };
int bend_begins(uint8_t* d, const Tile& t, Live& l, bool force, Bending& o) // 0: not a piece this knows, 1: nothing to do, 2: it has to be bent
{
    o.d = d; o.t = &t; o.l = &l; std::vector<Part>& found = o.found; found.clear(); if (!read_parts(d, found)) return 0; rock_marks(d, found); if (!is_ground(t, found)) return 0;
    if (!force && l.as_built && l.model == d && std::memcmp(l.head.data(), found[0].points, 128) == 0) return 1;
    bool fresh = l.model != d || l.parts.size() != found.size();
    for (size_t i = 0; !fresh && i < found.size(); ++i) fresh = found[i].points != l.parts[i].points || std::memcmp(found[i].points, l.parts[i].wrote.data(), 128) != 0;
    if (fresh && !gate_near(t.x, t.y, t.half) && all_as_built(t, !force)) { l.model = d; l.parts.clear(); l.as_built = true; std::memcpy(l.head.data(), found[0].points, 128); return 1; } l.as_built = false; o.fresh = fresh;
    if (fresh) { l.model = d; l.parts = std::move(found); std::memcpy(l.box, d + 0x20, 16); std::memcpy(l.box + 4, d + 0x38, 4); std::memcpy(l.box + 5, d + 0x48, 4); }
    if (!fresh) for (size_t i = 0; i < found.size(); ++i) { Part& p = l.parts[i]; p.card = found[i].card; p.points_where = found[i].points_where; p.groups_where = found[i].groups_where; p.paint = found[i].paint; p.covers = found[i].covers; }
    return !fresh && !force ? 1 : l.parts.empty() ? 0 : 2;
}
void bend_works(Bending& o) // the points are held (Writing) by the tick
{
    uint8_t* const d = o.d; const Tile& t = *o.t; Live& l = *o.l; g_noted = {}; if (o.fresh) for (Part& p : l.parts) remember(p);
    float lo = 9e9f, hi = -9e9f; const bool keeps = o.fresh && can_remember(t); if (o.fresh) { l.rest.reset(); if (keeps) { l.rest = std::make_shared<Rest>(); l.rest->loaded = as_loaded(t, l.parts); } }
    const Mark of = l.rest ? made_of(l.rest->loaded, t) : Mark{};
    if (!keeps || !piece_kept(t, l.parts, of, &lo, &hi)) { // one that came back as it was here before is finished with that
        std::vector<Asked> asked; if (l.rest) g_noted = {&asked, l.parts.data()}; go_down(t, l.parts[0]); for (size_t i = 0; i < l.parts.size(); ++i) bend(l.parts[i], t, &lo, &hi, i ? &l.parts[0] : nullptr); rock_over(l.parts, t); g_noted = {}; if (keeps) keep_piece(t, l.parts, of, std::move(asked), lo, hi); else if (l.rest) { l.rest->of = of; l.rest->asked = std::move(asked); l.rest->lo = lo; l.rest->hi = hi; l.rest->at = now(); l.rest->waits = true; }
    } else l.rest->waits = false;
    const float x0 = get<float>(d, 0x30), y0 = get<float>(d, 0x34), x1 = get<float>(d, 0x40), y1 = get<float>(d, 0x44); put<float>(d, 0x38, lo); put<float>(d, 0x48, hi); put<float>(d, 0x28, (lo + hi) / 2); inner_told(d, lo, hi);
    put<float>(d, 0x2C, std::sqrt((x1 - x0) * (x1 - x0) + (y1 - y0) * (y1 - y0) + (hi - lo) * (hi - lo)) / 2);
}
void bend_ends(Bending& o, Cost& cost)
{
    for (Part& p : o.l->parts) { cost.points += p.n; cost.bytes += p.point_bytes + p.group_bytes; } ++cost.tiles;
    for (Part& p : o.l->parts) send({{p.points, p.point_bytes, p.place >= 0 ? p.card + static_cast<uint64_t>(p.place) : 0, p.points_where, p.place >= 0 ? p.n : 0, p.place, up_in(p)}, {p.groups, p.group_bytes + (p.holed ? corner_bytes(p) : 0), 0, p.groups_where}});
}
bool bend_careful(Bending& o) { __try { bend_works(o); return true; } __except (EXCEPTION_EXECUTE_HANDLER) { g_noted = {}; return false; } } // on a helper: a fault there would end the game, the tick has its own net
bool reshape_model(uint8_t* d, const Tile& t, Live& l, Cost& cost, bool force)
{
    const double a = now(); Bending o; if (const int todo = bend_begins(d, t, l, force, o); todo < 2) return todo == 1; { const Writing writing; bend_works(o); } const double b = now(); bend_ends(o, cost); cost.work += b - a; cost.sent += now() - b; return true;
}
struct Next { uint8_t* d; const Tile* t; Live* l; };
void reshape_all(const std::vector<Next>& all, Cost& cost, bool force) // several pieces side by side
{
    static std::vector<Bending> todo; constexpr size_t Most = 32; for (size_t from = 0; from < all.size(); from += Most) { // in rounds: who reads the points for the card waits no longer than one of them
        const double a = now(); todo.clear(); for (size_t i = from; i < std::min(from + Most, all.size()); ++i) { Bending o; if (bend_begins(all[i].d, *all[i].t, *all[i].l, force, o) == 2) todo.push_back(std::move(o)); }
        if (!todo.empty()) { const Writing writing; side_by_side(static_cast<int>(todo.size()), [&](int i) { Bending& o = todo[static_cast<size_t>(i)]; o.bad = !bend_careful(o); }); } const double b = now();
        for (Bending& o : todo) if (o.bad) { o.l->model = nullptr; o.l->parts.clear(); static int told = 0; if (told++ < 3) log("[Sculptor] A FAULT while a piece at %.0f %.0f was bent", o.t->x, o.t->y); } else bend_ends(o, cost); cost.work += b - a; cost.sent += now() - b; }
}
Next in_memory(uint32_t index) // d is null: the piece is not in memory
{
    const Tile& t = g_tiles[index]; Live& l = g_live[index]; if (l.slot == UINT32_MAX) l.slot = slot_of(t); if (l.slot == UINT32_MAX) return {}; uint8_t* const d = model_at(l.slot, t); if (!d) l.model = nullptr; return {d, &t, &l};
}
bool reshape(uint32_t index, Cost& cost, bool force) { const Next n = in_memory(index); return n.d && reshape_model(n.d, *n.t, *n.l, cost, force); }

template <class F> void tiles_round(float x, float y, float r, F f)
{
    for (int j = down(static_cast<int>(std::floor(y - r)) - 2); j <= down(static_cast<int>(std::floor(y + r)) + 2); ++j) for (int i = down(static_cast<int>(std::floor(x - r)) - 2); i <= down(static_cast<int>(std::floor(x + r)) + 2); ++i) {
        const auto k = g_near.find(key(i, j)); if (k != g_near.end()) for (const uint32_t t : k->second) f(t);
    }
}
void brush(float x, float y, float r, float h) // a soft round hill (or a hollow)
{
    for (int j = static_cast<int>(std::floor(y - r)); j <= static_cast<int>(std::ceil(y + r)); ++j) for (int i = static_cast<int>(std::floor(x - r)); i <= static_cast<int>(std::ceil(x + r)); ++i) {
        const float d = std::hypot(static_cast<float>(i) - x, static_cast<float>(j) - y) / r; if (d >= 1) continue;
        g_change[key(down(i), down(j))][static_cast<size_t>((j & 63) * 64 + (i & 63))] += h * (.5f + .5f * std::cos(d * 3.14159265f));
    }
}
#include "editor.inl"
#include "boxes.inl"

struct { float x = 0, y = 0, r = 0, h = 0, have = 0; double from = 0, last = 0; float seconds = 0; uint32_t steps = 0; Cost cost; double worst = 0; bool on = false; } g_wave;

void redo(float x, float y, float r, const char* what)
{
    Cost c; uint32_t missing = 0; const double a = now(); tiles_round(x, y, r, [&](uint32_t t) { if (!reshape(t, c, true)) ++missing; });
    log("[Sculptor] %s: %u tiles, %u points, %.0f KB, %.2f ms to bend, %.2f ms to send, %.2f ms in all; %u tiles not in memory or unknown", what, c.tiles, c.points, static_cast<double>(c.bytes) / 1024, c.work, c.sent, now() - a, missing);
}
void obey(const char* t)
{
    float x, y, r, h, s;
    if (std::sscanf(t, "bump %f %f %f %f", &x, &y, &r, &h) == 4 && r >= 2 && r <= 400) { brush(x, y, r, h); redo(x, y, r, "bump"); }
    else if (std::sscanf(t, "wave %f %f %f %f %f", &x, &y, &r, &h, &s) == 5 && r >= 2 && r <= 400) { g_wave = {}; g_wave.x = x; g_wave.y = y; g_wave.r = r; g_wave.h = h; g_wave.seconds = s; g_wave.from = g_wave.last = now(); g_wave.on = true; log("[Sculptor] wave begins"); }
    else if (std::strncmp(t, "reset", 5) == 0) { g_change.clear(); Cost c; const double a = now(); for (auto& [i, l] : g_live) if (l.model) reshape(i, c, true); log("[Sculptor] reset: %u tiles, %.2f ms", c.tiles, now() - a); }
    else if (std::sscanf(t, "tiles %f %f %f", &x, &y, &r) == 3) {
        tiles_round(x, y, r, [&](uint32_t i) { const Tile& q = g_tiles[i]; const uint32_t slot = slot_of(q); uint8_t* const d = slot == UINT32_MAX ? nullptr : model_at(slot, q); std::vector<Part> p; const bool ok = d && read_parts(d, p);
            log("[Sculptor] %s at %.0f %.0f: slot %d, %s, %zu parts, %u points, faces %s", q.kind != kTwin ? "tile" : q.half > 40 ? "far piece" : "twin", q.x, q.y, static_cast<int>(slot), !d ? "not in memory" : ok ? "readable" : "UNKNOWN BUILD", p.size(), ok ? p[0].n : 0, ok && p[0].facing >= 0 ? "known" : "?");
            if (ok) { std::vector<uint64_t> at_(p[0].n); std::memcpy(at_.data(), p[0].points + p[0].place, 8ull * p[0].n); std::vector<V> P_; unpack(p[0], p[0].points, at_.data(), P_); float top = -9e9f, near_ = 9e9f, here = 0; for (const V& v : P_) { top = std::max(top, q.z + v.v[2]); const float e = std::hypot(q.x + v.v[0] - x, q.y + v.v[1] - y); if (e < near_) { near_ = e; here = q.z + v.v[2]; } } log("[Sculptor]   its top %.2f, at the place asked for %.2f (%.1f m beside it); the editor says %.2f", top, here, near_, height(x, y)); } });
    }
    else if (std::sscanf(t, "light %f %f", &x, &y) == 2) tiles_round(x, y, 1, [&](uint32_t i) {
        const auto l = g_live.find(i); if (l == g_live.end() || l->second.parts.empty()) return; const Part& p = l->second.parts[0]; std::lock_guard g(g_kept_lock); const auto k = g_kept.find(p.card + static_cast<uint64_t>(p.place));
        if (k == g_kept.end()) log("[Sculptor] light at %.0f %.0f: no order kept (points at %p, for the card %llx, + %d)", g_tiles[i].x, g_tiles[i].y, p.points, p.card, p.place);
        else { const Geometry& q = k->second.geometry[0]; log("[Sculptor] light at %.0f %.0f: order kept, place %d, turn %llx, formats %u %u, %u indices, %u points, step %llx, flags %u", g_tiles[i].x, g_tiles[i].y, p.place, q.turn, q.index_format, q.point_format, q.indices, q.points, q.step, k->second.order.flags); }
    });
    else if (std::sscanf(t, "who %f %f", &x, &y) == 2) { if (!g_noting.exchange(true)) log("[Sculptor] who: every form is noted from now on"); g_who_x = x; g_who_y = y; g_who = true; log("[Sculptor] heard so far: %u orders with %u ready forms, %u orders with %u to build, %u copies, %zu forms known", g_heard[0].load(), g_heard[1].load(), g_heard[2].load(), g_heard[3].load(), g_heard[4].load(), g_seen.size()); }
    else if (int slide_ = 0; std::sscanf(t, "slide %d %f", &slide_, &x) == 2) set_slider(slide_, x);
    else if (std::strncmp(t, "esc", 3) == 0) U.esc = g_open.load();
    else if (std::strncmp(t, "poked", 5) == 0) g_only_poked = true; else if (int most_ = 0; std::sscanf(t, "most %d", &most_) == 1) { g_most = g_most_wished = static_cast<size_t>(std::clamp(most_, 1, 20000)); g_things_new = true; log("[Sculptor] most: %zu things at once", g_most); }
    else if (std::strncmp(t, "draw ", 5) == 0) { // tests only: a road half drawn: style, 1 for a bridge, how high above the land, then its bends
        int style = 1, up_ = 0, n = 0, k_ = 0; float lift_ = 0; if (std::sscanf(t + 5, "%d %d %f%n", &style, &up_, &lift_, &n) != 3) return; R.on = true; R.tool = Draw; R.style = std::clamp(style, 0, Styles - 1); R.look = kStyle[R.style].look; R.bridge = up_ != 0; R.lift = lift_; R.now.clear(); R.start = 0; E.mx = -1;
        for (const char* q = t + 5 + n; std::sscanf(q, "%f %f%n", &x, &y, &k_) == 2; q += k_) { const float a[3] = {x, y, height(x, y)}; R.now.push_back(bend_here(a)); log("[Sculptor] draw: bend at %.1f %.1f, land %.2f", x, y, a[2]); } }
    else if (int s0_ = 0, s1_ = 0; std::sscanf(t, "blueprint %d %d", &s0_, &s1_) == 2) { g_plan_alpha = std::clamp(s0_, 0, 255); g_line_alpha = std::clamp(s1_, 0, 255); for (Strip& z : g_plans) { z.bright = -1; z.laid.mark = 0; } } // tests only: how strong its surface and its lines are
#ifdef ATLASVI_TRY
    else if (int bo_ = 0; std::sscanf(t, "boxes %d", &bo_) == 1) boxes_order(bo_ != 0);
    else if (float mo_[7]{}; std::sscanf(t, "mount %f %f %f %f %f %f %f", mo_, mo_ + 1, mo_ + 2, mo_ + 3, mo_ + 4, mo_ + 5, mo_ + 6) == 7) { act(IdGround); act(static_cast<int>(IdTool) + static_cast<int>(Mountain)); act(static_cast<int>(IdMountKind) + static_cast<int>(mo_[0])); mount_size() = {mo_[1], mo_[2], mo_[3], mo_[4], mount_size().seed}; Mo.rest = false; mount_click(mo_[5], mo_[6]); log("[Sculptor] a mountain is asked for: %s", E.say.c_str()); } // which shape, high, long, wide, turned, where
    else if (float st_[4] = {1, -1, -1, -1}; std::sscanf(t, "stones %f %f %f %f", st_, st_ + 1, st_ + 2, st_ + 3) >= 1) { std::memcpy(roadlook::stones_try, st_, sizeof st_); for (auto& [n_, q_] : roadlook::kept) q_.has = 0; ++roadlook::version; for (Strip& z : g_strips) z.has = 0; log("[Sculptor] stones: %.2f times as uneven, relief %.2f, contrast %.2f, bumps %.2f", st_[0], st_[1], st_[2], st_[3]); } // how paving looks and feels
    else if (float live_ = 0; std::sscanf(t, "live %f", &live_) == 1) { g_plants_live = live_; g_things_new = true; } // how far out trees that are not built yet stand as objects
    else if (float sky_ = 0; std::sscanf(t, "sky %f", &sky_) == 1) world_top(reinterpret_cast<uint8_t*>(g_base), sky_); // how high the game's world is
    else if (int mark_ = 0, count_ = 0; std::sscanf(t, "lakemark %d %d", &mark_, &count_) == 2) { g_lake_mark = static_cast<uint8_t>(mark_); g_lake_count = count_ != 0; Wt.shown.clear(); Wt.looked = 0; log("[Sculptor] lakemark %d %d", mark_, count_); }
    else if (std::sscanf(t, "lightof %f %f", &x, &y) == 2) { // the light of the ground here, piece by piece, and what the rule says to it
        log("[Sculptor] lightof: known %d ready %d soft %d counts %d often %.2f", g_ground_look.known, g_ground_look.ready, g_ground_look.soft, g_ground_look.counts, static_cast<double>(g_ground_look.often)); tiles_round(x, y, 1, [&](uint32_t i_) { const Tile& q = g_tiles[i_]; const struct Live& l_ = g_live[i_]; if (std::fabs(q.x - x) > q.half || std::fabs(q.y - y) > q.half || !l_.model) return; if (l_.parts.empty()) { log("[Sculptor] lightof: half %.0f, as it was loaded", static_cast<double>(q.half)); return; }
            const Part& p_ = l_.parts[0]; Base b_; const bool has_ = base_of(p_.paint, b_); uint32_t is_ = 0, was_ = 0, mix_ = 0; const size_t k_ = p_.n / 2; if (p_.light >= 0) std::memcpy(&is_, p_.points + p_.light + 4 * k_, 4); if (p_.mixed >= 0) std::memcpy(&mix_, p_.points + p_.mixed + 4 * k_, 4); if (p_.was_light.size() == p_.n) was_ = p_.was_light[k_]; log("[Sculptor] lightof: half %.0f, %zu parts, %u points, step %d, light %08X was %08X, mixture %08X, paint read %d counts %d", static_cast<double>(q.half), l_.parts.size(), p_.n, step_of(p_, q), is_, was_, mix_, has_, has_ ? b_.counts : -1); }); }
    else if (unsigned long long wall_[3]{}; std::sscanf(t, "walls %llx %llx %llx %f %f %f %f", &wall_[0], &wall_[1], &wall_[2], &g_wall_look[0], &g_wall_look[1], &g_wall_look[2], &g_wall_look[3]) >= 3) { int done_ = 0, there_ = 0; for (int k = 0; k < 3; ++k) { g_wall_pictures[k] = wall_[k]; there_ += g_paints.of(wall_[k]) != nullptr; } for (Strip& z : g_strips) if (z.state == 2 && !z.parts.empty()) { calm(z.parts[0].paint); ++done_; } log("[Sculptor] walls: %d pieces, %d of 3 pictures known", done_, there_); }
    else if (std::strncmp(t, "memory ", 7) == 0) { // where does this stand in memory? hex digits; the first 24 places, 96 bytes from 16 before on
        std::vector<uint8_t> want_; for (const char* q = t + 7; q[0] && q[1] && std::isxdigit(static_cast<unsigned char>(q[0])); q += 2) { char two_[3] = {q[0], q[1], 0}; want_.push_back(static_cast<uint8_t>(std::strtoul(two_, nullptr, 16))); } if (want_.size() < 4) return;
        std::thread([want_] { size_t seen_ = 0, found_ = 0; MEMORY_BASIC_INFORMATION r_{}; std::vector<uint8_t> b_(1 << 20); for (uint8_t* at_ = nullptr; found_ < 24 && VirtualQuery(at_, &r_, sizeof r_); at_ = static_cast<uint8_t*>(r_.BaseAddress) + r_.RegionSize) { if (r_.State != MEM_COMMIT || (r_.Protect & (PAGE_NOACCESS | PAGE_GUARD | PAGE_WRITECOMBINE)) || !(r_.Protect & (PAGE_READWRITE | PAGE_READONLY | PAGE_WRITECOPY))) continue;
                for (size_t o = 0; o < r_.RegionSize && found_ < 24; o += b_.size() - 64) { SIZE_T n = 0; if (!ReadProcessMemory(GetCurrentProcess(), static_cast<uint8_t*>(r_.BaseAddress) + o, b_.data(), std::min(b_.size(), r_.RegionSize - o), &n) || n < want_.size()) break; seen_ += n; for (const uint8_t* p = b_.data(), *e = p + n - want_.size() + 1; p < e;) { p = static_cast<const uint8_t*>(std::memchr(p, want_[0], static_cast<size_t>(e - p))); if (!p) break; if (std::memcmp(p, want_.data(), want_.size()) == 0) { uint8_t* const where_ = static_cast<uint8_t*>(r_.BaseAddress) + o + (p - b_.data()); uint8_t k_[96]{}; SIZE_T m = 0; ReadProcessMemory(GetCurrentProcess(), where_ - 16, k_, 96, &m); std::string h_; char x_[4]; for (size_t i = 0; i < m; ++i) { std::snprintf(x_, sizeof x_, i % 4 ? "%02x" : " %02x", k_[i]); h_ += x_; } if (where_ < want_.data() || where_ >= want_.data() + want_.size()) { log("[Sculptor] memory %p (region %p, %zu KB, %lx):%s", static_cast<void*>(where_), r_.BaseAddress, r_.RegionSize >> 10, r_.Protect, h_.c_str()); ++found_; } } ++p; } if (n < b_.size()) break; } }
            log("[Sculptor] memory: %zu places, %zu MB looked through", found_, seen_ >> 20); }).detach(); }
#endif
    else if (std::strncmp(t, "things", 6) == 0) { size_t there_ = 0, parts_ = 0; for (const Stood& l : g_stood) if (l.state) { ++there_; parts_ += l.part; } { size_t l_ = 0; for (const Strip& z : g_plans) l_ += z.state == 2 && z.has; log("[Sculptor] blueprint: %zu pieces, %zu lie there, %zu stretches", g_plans.size(), l_, g_plan_shown.size()); } log("[Sculptor] things: %zu wanted, %zu there (%zu of them parts of houses), %zu kinds not known, at most %zu", g_wanted, there_, parts_, g_unknown.size(), g_most); }
    else if (int on_ = 0; std::sscanf(t, "between %d", &on_) == 1) { static const bool can = g_between; g_between = can && on_; g_step_how = on_ > 1; g_back = on_ > 2 ? static_cast<uint32_t>(on_ - 2) : 0; log("[Sculptor] changed ground goes to the card %s, and %u older ones count for the light", !g_between ? "at once" : on_ == 1 ? "between two pictures" : "in step with the picture", g_back.load()); }
    else if (int lamp_ = 0, tint_[6]{}; std::sscanf(t, "shine %d", &lamp_) == 1) { Light q{}; const int n_ = std::sscanf(t, "shine %*d %f %f %f %d %d %d %d %d %d %f", &q.reach, &q.night, &q.day, tint_, tint_ + 1, tint_ + 2, tint_ + 3, tint_ + 4, tint_ + 5, &q.sides); if (n_ >= 6 && lamp_ > 0 && lamp_ < static_cast<int>(std::size(g_light))) { const auto c_ = [&](int i) { return static_cast<uint32_t>(tint_[i] << 16 | tint_[i + 1] << 8 | tint_[i + 2]); }; q.from = g_light[lamp_].from; q.rgb = c_(0); q.noon = n_ >= 9 ? c_(3) : q.rgb; g_light[lamp_] = q; } } // tests only: another light in the tunnels
    else if (float lens_ = 0; std::sscanf(t, "lens %f", &lens_) == 1) { if (g_open && E.cam) Call().u(E.cam).f(std::clamp(lens_, 5.f, 130.f)).go(0x77262BD6D89991A6); } // tests only: a wider picture; what the mouse points at is still counted with 55 degrees
    else if (int bare_ = 0; std::sscanf(t, "bare %d", &bare_) == 1) g_bare = bare_ != 0;
    else if (char wood_[60]{}; std::sscanf(t, "wood %59[^\n]", wood_) == 1) { act(IdPlants); for (size_t i = 0; i < g_brushes.size(); ++i) if (g_brushes[i].name == wood_) Pl.now = static_cast<int>(i); feel_brush(); act(IdPlantTool + 2); act(IdForest); log("[Sculptor] wood: %s, %zu fields", brush_now()->name.c_str(), Fo.fields.size()); } // Grow forests with this brush
    else if (float trees_ = 0; std::sscanf(t, "trees %f", &trees_) == 1) { g_tree_sight = trees_; log("[Sculptor] trees as far as %.1f times", trees_); }
    else if (!std::strcmp(t, "sight?")) log("[Sculptor] sight now %.2f, whole trees %.2f", g_sight, std::min(g_sight, g_tree_sight > 0 ? g_tree_sight : g_sight));
    else if (float far_ = 0; std::sscanf(t, "sight %f", &far_) == 1) { g_sight_free = far_ <= 0; g_wide_sight = far_ > 0 ? far_ : 5; log("[Sculptor] sight %.1f%s", g_wide_sight, g_sight_free ? " at most" : ""); } // 0: as far as the PC manages
    else if (int id_ = 0; std::sscanf(t, "press %d", &id_) == 1) { const Hit* hit_ = last_hit(id_); log("[Sculptor] press %d: %s", id_, hit_ ? "yes" : "NOT THERE"); if (hit_) { const int x_ = static_cast<int>(hit_->x + hit_->w / 2), y_ = static_cast<int>(hit_->y + hit_->h / 2); std::lock_guard g(g_events_lock); for (const Did w_ : {Did::Move, Did::LeftDown, Did::LeftUp}) g_events.push_back({w_, x_, y_, 0, false, false}); } }
    else if (std::strncmp(t, "kinds ", 6) == 0) kinds::take_in(t + 6); // tests: a new list of kinds
    else if (std::strncmp(t, "keys ", 5) == 0) { std::lock_guard g(g_events_lock); for (const char* c_ = t + 5; *c_; ++c_) for (const Did w_ : {Did::KeyDown, Did::KeyUp}) g_events.push_back({w_, 0, 0, *c_ == '<' ? VK_BACK : *c_ == '^' ? VK_ESCAPE : *c_ == '_' ? VK_SPACE : std::toupper(static_cast<unsigned char>(*c_)), false, false}); } // tests: typing
    else if (int mx_ = 0, my_ = 0, mv_ = 0; std::sscanf(t, "mouse %d %d %d", &mx_, &my_, &mv_) == 3) { std::lock_guard g(g_events_lock); g_events.push_back({Did::Move, mx_, my_, 0, false, false}); if (mv_) g_events.push_back({Did::Wheel, 0, 0, mv_, false, false}); } // tests: the mouse goes there, and its wheel turns
    else if (int do_ = 0; std::sscanf(t, "act %d", &do_) == 1) { act(do_); log("[Sculptor] act %d", do_); } // tests only, this one and the next three: a button by its number
    else if (int q_[4]{}; std::sscanf(t, "coat %d %d %d %d", q_, q_ + 1, q_ + 2, q_ + 3) == 4) kCoat[std::clamp(q_[0], 0, Surfaces - 1)].tint = tint(q_[1], q_[2], q_[3]);
    else if (std::strncmp(t, "sizes ", 6) == 0) { // tests only: how big are these models? Asked for first, measured when the order comes again
        int n_ = 0; for (const char* q = t + 6; *q;) { char* e_ = nullptr; const uint64_t m_ = std::strtoull(q, &e_, 16); if (e_ == q) break; q = e_; while (*q == ' ') ++q; Call v_; v_.u(m_); if (!v_.go(0xF848F103C6D37271) || !(v_.c.returns[0] & 1)) { log("[Sculptor] size %016llX: not in the game", static_cast<unsigned long long>(m_)); continue; } Call l_; l_.u(m_); const bool in_ = l_.go(0x622A2E49ED7C4747) && (l_.c.returns[0] & 1); if (!in_) { Call().u(m_).u(0).go(0x9DB903CF05D701C5); }
            alignas(64) uint64_t a_[8]{}, b_[8]{}; Call d_; /* the game writes them as whole vectors: an odd place here faults, and leaves its lock shut */ d_.u(m_).u(reinterpret_cast<uint64_t>(a_)).u(reinterpret_cast<uint64_t>(b_)); if (!d_.go(0x2FAB58182347222A)) continue; float p_[8], r_[8]; std::memcpy(p_, a_, 32); std::memcpy(r_, b_, 32); log("[Sculptor] size %016llX %s lo %.2f %.2f %.2f %.2f hi %.2f %.2f %.2f %.2f", static_cast<unsigned long long>(m_), in_ ? "loaded" : "not loaded", p_[0], p_[1], p_[2], p_[4], r_[0], r_[1], r_[2], r_[4]); if (in_) Call().u(m_).go(0xD742B065B5269106); ++n_; } log("[Sculptor] sizes: %d", n_); }
    else if (std::sscanf(t, "down %f", &x) == 1) { if (!g_roads.ways.empty()) { const int wid_ = g_roads.ways.back().id; act(IdRoads); act(static_cast<int>(IdRoad) + static_cast<int>(Hand)); Z.ways = {wid_}; for (int i = 0; i < 100 && x > 0; ++i, x -= 1) lift_roads(-1); done_moving(); const std::vector<Gate> m_ = gates_of(*way(wid_)); log("[Sculptor] down: %zu points, %zu mouths", way(wid_)->p.size(), m_.size()); for (const Gate& g_ : m_) log("[Sculptor] mouth at %.1f %.1f %.1f into %.2f %.2f, land over it %.1f", g_.x, g_.y, g_.z, g_.nx, g_.ny, height(g_.x + 2 * g_.nx, g_.y + 2 * g_.ny) - g_.z); clear_picks(); } }
    else if (int at_ = 0; std::sscanf(t, "sink %d %f", &at_, &x) == 2) { if (!g_roads.ways.empty()) { Way& w_ = g_roads.ways.back(); act(IdRoads); R.tool = Move; Pt.node = 0; Pt.way = w_.id; Pt.point = at_; if (const float* const a_ = point_at()) { point_lift(x); point_done(); const Way* const q2_ = way(Pt.way); log("[Sculptor] sink: point %d by %.1f, now %.1f; %zu stretches, %zu mouths", at_, x, a_[2], q2_ ? q2_->parts.size() : 0, gates_of(*q2_).size()); } else log("[Sculptor] sink: NO such point"); } }
    else if (int s_ = 0; std::sscanf(t, "surface %d", &s_) == 1) R.look.surface = std::clamp(s_, 0, Surfaces - 1);
    else if (std::strncmp(t, "stuff?", 6) == 0) tell_materials(); // tests: only says what the solid twins are made of
    else if (unsigned long long stuff_ = 0; std::sscanf(t, "stuff %llx", &stuff_) == 1) { roadlook::feel = false; /* else it would be put right again */ if (!g_materials.of) find_materials(); uint64_t is_ = 0; int many_ = 0; for (Solid& twin_ : g_solids) if (twin_.state == 2) if (const uint64_t had_ = solid_stuff(twin_, 0), to_ = stuff_ > 0xFFFF ? stuff_ : as_loaded((had_ & ~0xFFFFull) | stuff_); had_ && to_) { is_ = twin_.wrote = solid_stuff(twin_, to_); ++many_; } char name_[48]; log("[Sculptor] the material of %d twins is %llx now, %s", many_, static_cast<unsigned long long>(is_), material_name(is_, name_)); } // tests: all solid twins are made of this now. Up to four digits: a number as it stands in files, else the whole word as it is in memory
    else if (int twin_on_ = 0, twin_way_ = 0; std::sscanf(t, "twins %d %d", &twin_way_, &twin_on_) == 2) { for (Solid& twin_s_ : g_solids) if (twin_s_.state == 2) { Stood twin_l_; twin_l_.h[0] = twin_s_.h[0]; twin_l_.h[1] = twin_s_.h[1]; const uint64_t twin_o_ = twin_on_ != 0; if (twin_way_ == 0) it(twin_l_).u(twin_o_).go(kVisible); else if (twin_way_ == 1) it(twin_l_).u(twin_o_).u(twin_o_).u(twin_o_).go(kSolid); else it(twin_l_).u(twin_o_).go(kFreeze); } } // tests: the unseen solid twins of the roads seen or not, solid or not, held or not
    else if (std::strncmp(t, "pick", 4) == 0) { if (!g_roads.ways.empty()) { int nth_ = 0; std::sscanf(t, "pick %d", &nth_); const int last_ = nth_ > 0 && nth_ <= static_cast<int>(g_roads.ways.size()) ? g_roads.ways[nth_ - 1].id : g_roads.ways.back().id; act(IdRoads); act(static_cast<int>(IdRoad) + static_cast<int>(Hand)); Z.ways = {last_}; } } // the road that was drawn last, or the one with this number in the list
    else if (std::sscanf(t, "lake %f %f", &x, &y) == 2) { W.tool = SeaLake; lake_press(x, y); end_stroke(); log("[Sculptor] lake: %zu lakes, chosen %d%s", g_sea.lakes.size(), Lk.which, E.say.empty() ? "" : (", \"" + E.say + "\"").c_str()); if (const Lake* const w_ = lake_now()) log("[Sculptor] lake: at %.1f %.1f, water %.2f, floor %.2f, runs out at %.2f, %zu boxes", w_->at[0], w_->at[1], w_->level, w_->bottom, w_->spill, w_->l.size()); }
    else if (std::sscanf(t, "water %f", &h) == 1) { lake_stand(h); sea_done(); if (const Lake* const w_ = lake_now()) log("[Sculptor] lake: water %.2f, %zu boxes", w_->level, w_->l.size()); }
    else if (std::strncmp(t, "lay", 3) == 0) { const bool ok_ = finish_road(0); log("[Sculptor] lay: %s, %zu roads", ok_ ? "yes" : "NO", g_roads.ways.size()); if (ok_) { const Way& w_ = g_roads.ways.back(); log("[Sculptor] lay: %zu points, under the land %s", w_.p.size(), under_land(w_) ? "YES" : "no"); } }
    else if (unsigned long long m_ = 0; std::sscanf(t, "put %llx %f %f %f", &m_, &x, &y, &r) == 4) { Thing h_; h_.model = m_; h_.turn = r; stand(h_, x, y, 0); touch_things(); g_things.push_back(h_); g_things_new = true; bridge_due(static_cast<int>(g_things.size()) - 1, h_); end_stroke(); log("[Sculptor] put: %016llX at %.1f %.1f %.1f, %s, %u parts", m_, h_.at[0], h_.at[1], h_.at[2], house_here(m_) ? "in the game" : "NOT IN THE GAME", along(m_).all); }
    else if (float t_ = 0; std::sscanf(t, "house %f %f %f", &x, &y, &t_) == 3) { for (const Kind& k_ : g_kinds) if (std::string(k_.name) == "With rooms inside") { Thing h_; h_.model = g_items[k_.first].model; h_.turn = t_; stand(h_, x, y, 0); touch_things(); g_things.push_back(h_); g_things_new = true; end_stroke(); log("[Sculptor] house: %016llX at %.1f %.1f %.1f", static_cast<unsigned long long>(h_.model), h_.at[0], h_.at[1], h_.at[2]); break; } }
    else if (std::strncmp(t, "open", 4) == 0) { if (!g_open) g_toggle = true; } else if (std::strncmp(t, "close", 5) == 0) { if (g_open) g_toggle = true; }
    else if (std::sscanf(t, "cam %f %f %f %f %f", &x, &y, &r, &h, &s) == 5) { E.x = x; E.y = y; E.z = r; E.turn = h; E.tilt = s; }
    else if (std::strncmp(t, "state", 5) == 0) log("[Sculptor] state: open %d, camera %.1f %.1f %.1f, tool %s, size %.0f, strength %.1f, undo %zu, redo %zu, waiting %zu, unsaved %d, mouse %.0f %.0f on %d, ground %d %.1f %.1f %.1f, view %.0f %.0f, window %d %d; light: %u kept, %u given again, %u unknown; in step %u: %u sets, %u copies, %u forms of older ground, %u gone, %u failed", g_open.load(), E.x, E.y, E.z, kTool[g_set.tool], g_set.size, g_set.strength, g_undo.size(), g_redo.size(), g_wait.size(), g_unsaved, E.mx, E.my, E.over_, E.hit, E.at[0], E.at[1], E.at[2], g_view_w.load(), g_view_h.load(), g_client_w.load(), g_client_h.load(), g_kept_seen.load(), g_again_given.load(), g_again_unknown.load(), g_step_how.load(), g_step_sets.load(), g_step_copies.load(), g_step_lows.load(), g_step_gone.load(), g_step_failed.load());
    else log("[Sculptor] not an order: %.80s", t);
}
std::vector<uint32_t> g_mine; // the tiles that carry changes of ours
void find_mine(bool anew)
{
    static size_t was[4]{}; static uint32_t k = 0; const size_t n[4] = {g_change.size(), g_paint.size(), g_built.size(), g_fit.size()}; if (!anew && std::memcmp(n, was, sizeof n) == 0 && ++k % 300) return; std::memcpy(was, n, sizeof n);
    static std::vector<uint8_t> had; had.assign(g_tiles.size(), 0); g_mine.clear(); const auto add = [&](const auto& all) { for (const auto& [f, v] : all) if (const auto l = g_near.find(f); l != g_near.end()) for (const uint32_t t : l->second) if (!had[t]) { had[t] = 1; g_mine.push_back(t); } }; add(g_change); add(g_paint); add(g_built); add(g_fit);
}
void came_back() // a tile that left memory and came back is the old one again. Looked for at every tick, so that it has its changes before it is drawn; whether one was loaded afresh at the same place, every tenth time
{
    find_mine(false); static uint32_t k = 0; ++k; Cost c; g_same_field.clear(); const double began = now(); static std::vector<Next> back; back.clear();
    for (size_t i = 0; i < g_mine.size(); ++i) {
        const uint32_t t = g_mine[i]; if (g_open && t < g_waits.size() && g_waits[t]) { const auto l = g_live.find(t); if (l == g_live.end() || (l->second.parts.empty() && !l->second.rest)) continue; } // changed for the first time and in the queue: it is bent there, a few in every picture (a new mountain bent 328 of them in one picture, half a second)
        if (i % 10 != k % 10) { const auto l = g_live.find(t); if (l == g_live.end() || l->second.slot == UINT32_MAX) continue; uint8_t* const d = model_at(l->second.slot, g_tiles[t]); if (!d) { l->second.model = nullptr; continue; } if (d == l->second.model) { if (l->second.rest && l->second.rest->waits && !E.pressing && now() - began < 1 && now() - l->second.rest->at > 300) keep_resting(d, g_tiles[t], l->second); continue; } }
        if (const Next n = in_memory(t); n.d) back.push_back(n);
    } reshape_all(back, c, false);
    if (const double ms = now() - began; ms > 15) log("[Sculptor] %u tiles that came back took %.0f ms in one picture, %.0f to bend, %.0f to send; so far %u were made and %u remembered (%.0f MB)", c.tiles, ms, c.work, c.sent, g_remembered.made.load(), g_remembered.found.load(), static_cast<double>(g_remembered.bytes) / 1048576);
    static uint32_t sum = 0; static double told = 0; sum += c.tiles; if (sum && now() - told > 2000) { log("[Sculptor] %u tiles came back into memory and got their changes again", sum); sum = 0; told = now(); }
}
void work()
{
    std::vector<std::string> o; { std::lock_guard g(g_orders_lock); o.swap(g_orders); } for (const std::string& s : o) obey(s.c_str());
    { std::vector<std::string> w; { std::lock_guard g(g_kept_lock); w.swap(g_who_says); } for (const std::string& s : w) log("[Sculptor] who: %s", s.c_str()); }
    if (g_wave.on) { // up and down once every 4 seconds
        const double t = (now() - g_wave.from) / 1000; const bool end = t >= g_wave.seconds; const float want = end ? 0.f : g_wave.h * static_cast<float>(std::sin(t * 3.14159265 / 2));
        brush(g_wave.x, g_wave.y, g_wave.r, want - g_wave.have); g_wave.have = want; const double a = now(); tiles_round(g_wave.x, g_wave.y, g_wave.r, [&](uint32_t i) { reshape(i, g_wave.cost, true); }); g_wave.worst = std::max(g_wave.worst, now() - a); ++g_wave.steps;
        if (end) { g_wave.on = false; const double n = g_wave.steps; log("[Sculptor] wave: %u steps in %.1f s = %.0f a second; each %.1f tiles, %.2f ms to bend, %.2f ms to send, the longest %.2f ms", g_wave.steps, t, n / t, g_wave.cost.tiles / n, g_wave.cost.work / n, g_wave.cost.sent / n, g_wave.worst); }
    } else { taking_tick(); came_back(); }
    boxes_tick();
    between_tick();
}
int fault(uint32_t code) { static int n = 0; if (n++ < 5) log("[Sculptor] A FAULT %08X", code); return EXCEPTION_EXECUTE_HANDLER; }
void fault_said(uint32_t code) { fault(code); }
int g_faults = 0;
void VISE_CALL tick(void*, double dt)
{
    __try { frame_takes(); work(); editor_tick(static_cast<float>(dt)); frame_ends(); }
    __except (fault(GetExceptionCode())) { frame_ends(); writing_ends(); g_hold = false; g_wave.on = false; if (++g_faults == 3 && g_open) { __try { close_editor(); } __except (EXCEPTION_EXECUTE_HANDLER) { g_open = false; } } } // never leaves the player behind a stuck camera
}
void VISE_CALL ordered(void*, vise_str_view_t, vise_str_view_t t)
{
    std::string s(t.data ? t.data : "", t.data ? t.len : 0); if (s.size() >= 2 && s.front() == '"') s = s.substr(1, s.size() - 2);
    std::lock_guard g(g_orders_lock); if (g_orders.size() < 1000) g_orders.push_back(std::move(s));
}
} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) || host->abi_major != VISE_ABI_MAJOR) return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[] = "IslandSculptor", author[] = "jazzuui";
    info->size = sizeof(*info); info->abi_major = VISE_ABI_MAJOR; info->abi_minor = 0; info->name = {name, sizeof name - 1}; info->version = {kVersion, sizeof kVersion - 1}; info->author = {author, sizeof author - 1};
    g_host = host;
    wchar_t pack[600]; const DWORD n = GetEnvironmentVariableW(L"SCULPTOR_ISLAND", pack, 600);
    if (!n || n >= 600) { log("[Sculptor] SCULPTOR_ISLAND is not set: asleep"); return VISE_OK; } // never does anything in a game that was not started for it
    if (!read_island(pack)) { log("[Sculptor] the island pack cannot be read: asleep"); return VISE_OK; }
    HANDLE f = CreateFileW(g_isle.tiles.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); if (f == INVALID_HANDLE_VALUE) { log("[Sculptor] the list of tiles is missing: asleep"); return VISE_OK; }
    TileRow row; DWORD got = 0; while (ReadFile(f, &row, sizeof row, &got, nullptr) && got == sizeof row) { g_near[key(down(static_cast<int>(std::floor(row.x))), down(static_cast<int>(std::floor(row.y))))].push_back(static_cast<uint32_t>(g_tiles.size())); g_tiles.push_back({row.number, row.name, row.x, row.y, row.z}); } CloseHandle(f); g_far_only = g_tiles.empty();
    if (HANDLE w = g_isle.twins.empty() ? INVALID_HANDLE_VALUE : CreateFileW(g_isle.twins.c_str(), GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, 0, nullptr); w != INVALID_HANDLE_VALUE) {
        TwinRow q; while (ReadFile(w, &q, sizeof q, &got, nullptr) && got == sizeof q) {
            const auto field = [](float v) { return down(static_cast<int>(std::floor(v))); }; const float r = q.half + (q.half == kDownHalf ? lower::kStep : -1); /* its edge looks at the land beside it too: lowered.inl */ for (int j = field(q.y - r); j <= field(q.y + r); ++j) for (int i = field(q.x - r); i <= field(q.x + r); ++i) g_near[key(i, j)].push_back(static_cast<uint32_t>(g_tiles.size()));
            g_tiles.push_back({q.number, q.name, q.x, q.y, q.z, kTwin, q.inside, q.half}); } CloseHandle(w);
    } else log("[Sculptor] no list of far twins: hollows will look black");
    vise_target_image_info_v1 image{}; image.size = sizeof image;
    if (host->target_image(host->ctx, &image) != VISE_OK || !image.base_address || image.coff_timestamp != kTitleStamp) { log("[Sculptor] another build of the game: asleep"); return VISE_OK; }
    g_base = image.base_address; if (!find_paints()) log("[Sculptor] the ways to change a paint are not where they were: new rock shows only its color until the map is saved");
    more_room();
    High.on = world_top(reinterpret_cast<uint8_t*>(g_base), kWorldTopWill); // before the game makes its copy. The game is the one this knows: the boxes of high land too
    vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = kRoomFor; d.detour = reinterpret_cast<void*>(&room_for); d.original = reinterpret_cast<void**>(&g_room_for); d.expected = kRoomForStart; d.expected_len = sizeof kRoomForStart;
    if (hook_on(host, d, g_hook) != VISE_OK) { log("[Sculptor] NO HOOK: the way to the card is not there, asleep"); return VISE_OK; }
    { static vise_handle_t at_{}; vise_hook_desc_v1 m{}; m.size = sizeof m; m.target_rva = kNewPicture; m.detour = reinterpret_cast<void*>(&new_picture); m.original = reinterpret_cast<void**>(&g_new_picture); m.expected = kNewPictureStart; m.expected_len = sizeof kNewPictureStart; const auto how = hook_on(host, m, at_); g_between = how == VISE_OK; log(how == VISE_OK ? "[Sculptor] the ground goes to the card between two pictures" : "[Sculptor] NO HOOK at the start of a picture (%d): the ground may flicker under the brush", static_cast<int>(how)); }
    { static vise_handle_t map_hook{}; vise_hook_desc_v1 m{}; m.size = sizeof m; m.target_rva = kMapCamera; m.detour = reinterpret_cast<void*>(&map_camera); m.original = reinterpret_cast<void**>(&g_map_camera); m.expected = kMapCameraStart; m.expected_len = sizeof kMapCameraStart; const auto how = hook_on(host, m, map_hook); g_border_works = how == VISE_OK; if (how != VISE_OK) log("[Sculptor] the map's border is held by another mod (%d)", static_cast<int>(how)); } hide_popups(host);
    { static vise_handle_t at_{}; g_walk = reinterpret_cast<Walk_t>(g_base + kWalk); g_model_at = reinterpret_cast<decltype(g_model_at)>(g_base + kModelAt); g_thing_of = reinterpret_cast<decltype(g_thing_of)>(g_base + kThingOf); vise_hook_desc_v1 m{}; m.size = sizeof m; m.target_rva = kTaken; m.detour = reinterpret_cast<void*>(&taken); m.original = reinterpret_cast<void**>(&g_taken); m.expected = kTakenStart; m.expected_len = sizeof kTakenStart; if (const auto how = hook_on(host, m, at_); how != VISE_OK) log("[Sculptor] NO HOOK for taken spots (%d): a called car can't come near a road", static_cast<int>(how)); }
    if (!swap_import(kOrderAt, reinterpret_cast<void*>(&order_heard), reinterpret_cast<void**>(&g_order)) || !swap_import(kBuildAt, reinterpret_cast<void*>(&build_heard), reinterpret_cast<void**>(&g_build)) || !swap_import(kCopyAt, reinterpret_cast<void*>(&copy_heard), reinterpret_cast<void**>(&g_copy_form))) log("[Sculptor] the shadows cannot follow the ground: hollows will look black");
    { HMODULE m = nullptr; wchar_t w[600]; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&g_faults), &m); const DWORD k = GetModuleFileNameW(m, w, 600); if (k && k < 600) { g_settings_at = w; const size_t dot = g_settings_at.rfind(L'.'); if (dot != std::wstring::npos) g_settings_at.resize(dot); g_settings_at += L".ini"; } read_settings(); if (playing()) as_player(); } // beside the plugin
    read_maps(); read_strips(); read_guides(g_isle.guide); if (!read_library(g_isle.library)) log("[Sculptor] no library of things"); else { find_pictures(g_isle.library); read_names(g_isle.library + L"\\names.txt"); mine_read(g_isle.library); }
    read_built(); keep_here(); if (!load()) { log("[Sculptor] THE SAVED WORK CANNOT BE READ: asleep, so that nothing is written over it"); return VISE_OK; }
    front_take(); if (HANDLE t = CreateThread(nullptr, 0, window_thread, nullptr, 0, nullptr)) CloseHandle(t);
    if (HANDLE t = CreateThread(nullptr, 0, start_thread, nullptr, 0, nullptr)) CloseHandle(t);
    static constexpr char order[] = "sculpt:order";
    const bool ok = host->subscribe_event(host->ctx, {order, sizeof order - 1}, &ordered, nullptr, &g_event) == VISE_OK && (build_listen(host), true) && host->register_tick(host->ctx, &tick, nullptr, &g_tick) == VISE_OK && host->register_hud(host->ctx, &draw, nullptr, &g_hud) == VISE_OK && host->register_key(host->ctx, &key_pressed, nullptr, &g_key) == VISE_OK;
    log("[Sculptor] v%s: %zu tiles in the list, %s", kVersion, g_tiles.size(), ok ? "ready for orders" : "NO ORDERS POSSIBLE");
    return VISE_OK;
}
VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1*) { front_give(); mount_end(); limits_end(); idle_back(); wind_back(); prompts_back(); room_end(); if (g_order) swap_import(kOrderAt, reinterpret_cast<void*>(g_order), nullptr); if (g_copy_form) swap_import(kCopyAt, reinterpret_cast<void*>(g_copy_form), nullptr); if (g_build) swap_import(kBuildAt, reinterpret_cast<void*>(g_build), nullptr); if (g_window) { PostMessageW(g_window, WM_QUIT, 0, 0); } if (!save_wait() && !g_dropped) g_unsaved = true; if (g_isle.ok && g_unsaved && !g_dropped) save(); if (g_settings_new) write_settings(); }
