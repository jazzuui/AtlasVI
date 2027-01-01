// AtlasVI Loader: a VISE plugin that lets the game start on a map of one's own, and lets AtlasVI's editor change that map while the game runs.
// Nothing is changed on the disk and nothing of the game is copied: it only answers the game's own questions about its files differently.
//
// 1. Files of the old land are left out by their number. While the game starts it registers every file of its packs, one by one, and asks the pack for the file's kind first. A file without a
//    known kind is passed over. This plugin answers "no known kind" for the files on the map's list, so the game never knows about them.
// 2. A loose file in mods\stream may carry its number as its name (hash_0123456789abcdef.zmap): VISE matches loose files by the number the game works out from the name, and most of the game's
//    placement files have names nobody knows. Some kinds of files (the shapes of areas, for one) are known by a short number as well, which cannot be worked out from the long one: it stands
//    behind it (hash_0123456789abcdef_01234567.zmt).
// 3. The game is told how high changed ground is, and where a placement file stands now. It does not look into a solid or a placement file for that: every pack has a table with the boxes of its
//    files, and a file is only wanted while its box is near. Ground lifted out of its old box would never become solid, so the boxes in the list go in place of the old ones.
// 4. Changed 3D files get their pictures. The pack also lists which pictures each of its 3D files needs, and the game asks for them only when the file it loads comes out of a pack: a loose file
//    would stay without (the far ground then looks like white gravel). For the files in the list the game is told about the copy in the pack at the two places where it asks for the pictures, and
//    nowhere else: the shape still comes from the loose file.
// 5. The reader of loose files gets more room. The game holds at most 400 of them open at once and stops when it wants one more; the big map alone asks for more than 1,000 pieces in one go. The
//    reader keeps them in a list it has a pointer to, so it gets a longer list, from the game's own memory, right after it was made.
// 6. The game's map looks again for its pieces. Every square of the map asks for its file by name once, when the map is made, and a square without a file stays empty for good. VISE signs in files
//    the game does not have at all later than that, so a new piece of land would never show: a square that found nothing asks once more whenever it is wanted.
// 7. A map may have colours of its own: the pictures of the ground lie in ten big files. When the folder "pools" holds a file of the same name (made from the player's own copy), the game opens
//    that one instead.
// 8. With "bare_map" everything the old land brings along by itself stays away: icons, painted areas, scenes, townsfolk, parked cars, zones, forbidden and warned areas, the lists and rows of the big map, the notes about things unlocked, ropes and strings of lamps, balls (bare_map.inl). AtlasVI's Build button works there too
//    (live_swap.hpp).
// 9. With "missions = off" the old land stays as it is, without its missions: none starts, the places where they begin have no marks, the big map has no story row (no_missions.hpp,
//    no_missions.inl).
// 10. With "clean" a bare map lets nothing of the old land come into being in the first place: no script of it starts and its places are hidden from the first moment, where
//    "bare_map" alone lets the game begin as always and keeps everything away from the arrival on.
// 11. A big map gets room: the game's stores for the kinds of files a map brings most of get more places, and the files of the map's second folder are signed in through further
//    sets of loose files beside the game's own reader, which holds 65,535 (more_files.inl).
//
// Where its settings come from: see setting() and README.md. Without a list it does nothing at all.
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <bit>
#include <mutex>
#include <charconv>
#include <string_view>
#include <windows.h>
#include <intrin.h>

#include <initializer_list>
#include <algorithm>
#include <atomic>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#include <cstring>
#include <memory>
#include <new>
#include <vector>

#include "../include/vise.h"
#include "ahead.hpp"
#include "hook.hpp"
#include "allowed.hpp"
#include "wave_list.hpp"
#include "own_cars.hpp"
#include "square_lists.hpp"
#include "list_healer.hpp"
#include "outline.hpp"
#include "old_land.hpp"
#include "old_lists.hpp"
#include "live_swap.hpp"
#include "leavers.hpp"
#include "loose_book.hpp"
#include "copied_squares.hpp"

namespace {

constexpr char kName[] = "AtlasVI Loader", kVersion[] = "1.2.6";
constexpr uint32_t kTitleStamp = 0x6AF783D4; // the build all of these places belong to: 1.0.2.1

// The game's two readers of files each have a table of functions; the slots are the same in both.
constexpr uint64_t kPackTable = 0x062FD480;  // the reader of packs
constexpr uint64_t kLooseTable = 0x0631CDD0; // the reader of loose files
constexpr uint64_t kSlotNumber = 0x2B8;      // "what number does this file's name have?"
constexpr uint64_t kSlotKind = 0x2C0;        // "what kind of file is this?"
constexpr uint64_t kSlotShort = 0x2B0;       // "what short number does this file's name have?"
constexpr uint64_t kPackKind = 0x05305ED0, kPackNumber = 0x05520AC0, kLooseNumber = 0x01FBF160, kLooseName = 0x009ED4D0, kLooseShort = 0x009ED480;

// Boxes: a slot of the pack reader hands out the row a file has in one of the pack's tables ...
constexpr uint64_t kSlotRow = 0x3F8, kPackRow = 0x028CE0B0, kSolidBoxes = 0x354D34A2F99040D1;
// ... and this function puts together what the pack's tables say about one placement file, before the file itself is read.
constexpr uint64_t kNotePlace = 0x023D14C0;
constexpr uint8_t kNotePlaceStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x55, 0x41, 0x54, 0x56, 0x57, 0x55, 0x53, 0x48, 0x83, 0xEC, 0x58};

// Pictures: this function notes for a file that is being signed in whether its pack lists pictures for it ...
constexpr uint64_t kNotePictures = 0x0518C3E0;
constexpr uint8_t kNotePicturesStart[] = {0x41, 0x57, 0x41, 0x56, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x30, 0x89, 0xC8, 0xF7, 0xD0};
// ... and this call, in the function that asks for the pictures of a file being loaded, looks up where the file is.
constexpr uint64_t kWhereCall = 0x0528F310, kWhere = 0x04E701F0, kLooseKind = 0x02A89930;
// ... and a little later in the same function this call writes the numbers of those pictures into a list.
constexpr uint64_t kFillCall = 0x0528F3C2, kFill = 0x004657A0;
// Whoever loads a file only comes to that function when the file carries the mark "has pictures": this call reads the mark.
// (The call itself lies across two pieces of eight bytes and cannot be changed in one go, so the function gets a hook.)
constexpr uint64_t kMarked = 0x050E6310;
constexpr uint8_t kMarkedStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x28, 0x0F, 0xB7, 0x15};
// Both functions first count the pictures the pack lists for the file, and go no further when there are none.
constexpr uint64_t kCount = 0x0518C4C0; // nobody else calls it
constexpr uint8_t kCountStart[] = {0x48, 0x83, 0xEC, 0x28, 0x48, 0x8B, 0x01, 0x41, 0x89, 0xD0};

// Room: this function makes the reader of loose files with its list of open files; and this one is the game's own "new".
constexpr uint64_t kMakeLoose = 0x01DD1AD0, kNew = 0x04F97130;
constexpr uint8_t kMakeLooseStart[] = {0x56, 0x57, 0x48, 0x83, 0xEC, 0x38, 0xC5, 0xF8, 0x29, 0x74, 0x24, 0x20, 0x48, 0x89, 0xCE, 0xE8};
constexpr uint32_t kRoom = 400, kMoreRoom = 4096;

// Map: the table of functions a square of the map has. One is told the name of the square's file and looks it up; one is called when the square is wanted; one asks whether its file has come.
constexpr uint64_t kSquareTable = 0x06315C20, kSlotSquareName = 0x08, kSlotSquareWant = 0x10, kSlotSquareCome = 0x18, kSquareName = 0x02A59790, kSquareWant = 0x02A58EB0, kSquareCome = 0x02A59920;
constexpr uint32_t kNoFile = 0x003FFFFF; // these bits of a square's file, all set: it has none

// The big map: the line that makes its camera sets how far it may zoom out ("0.1"); its menu then goes on to 0.04, about 10.7 km across the screen. Half the number shows twice as much.
constexpr uint64_t kZoomLine = 0x022C69E7;
constexpr uint8_t kZoomLineIs[] = {0xC7, 0x86, 0x4C, 0x04, 0x00, 0x00, 0xCD, 0xCC, 0xCC, 0x3D};
// The map's FOG is drawn into a picture that shows 260 m / zoom up and down from its middle, but never more than 8192 m. One line reads that number, and nothing else does.
constexpr uint64_t kReachLine = 0x02A6195E, kReach = 0x06165068;
constexpr uint8_t kReachLineIs[] = {0xC5, 0xFA, 0x10, 0x1D, 0x02, 0x37, 0x70, 0x03};
constexpr float kReachIs = 8192.0f;
// The big map is looked at by a real camera with a lens of 14 degrees that climbs 1042 m / zoom high and sees 30000 m far: zoomed out farther than 0.035 all the
// land is out of its sight. The line that says how far it sees; only the map uses it.
constexpr uint64_t kSightLine = 0x00ACA62A;
constexpr uint8_t kSightLineIs[] = {0xC7, 0x44, 0x24, 0x20, 0x00, 0x60, 0xEA, 0x46};
constexpr float kSight = 120000.0f;

constexpr uint32_t kNoKind = 0xFF, kPlacement = 0x49, kSolid = 0x06;
constexpr size_t kMostOwnPictures = 48, kLongestList = 512; // pictures: of our own for all, and in the whole list of one file

using Kind = uint32_t (*)(void* self, uint32_t handle);
using Number = uint64_t (*)(void* self, uint32_t handle);
using Name = const char* (*)(void* self, uint32_t handle, char* text, uint32_t size, uint32_t);

using Note = void (*)(uint32_t file, uint32_t handle, void* reader);
using Where = uint32_t* (*)(uint32_t* handle, uint32_t file);

using Make = void* (*)(void* self);
using New = void* (*)(size_t bytes);

using Row = const void* (*)(void* self, uint64_t table, uint32_t handle);
using NotePlace = void* (*)(void* note, uint64_t number, void* values, const void* row, const void* row_too);

using SquareName = bool (*)(void* square, uint64_t name);
using SquareWant = uint64_t (*)(void* square, bool want, uint32_t who);
using SquareCome = uint64_t (*)(void* square, const void* layers);

struct alignas(32) Square { // a square of the map, as far as it matters here
    uint64_t unused[4];
    uint32_t file;
    uint32_t more[2];
    uint8_t here; // its file is in memory and may be drawn
    uint8_t rest[3];
    uint64_t models;   // the file
    uint32_t known;    // so many models the file has; 0: the places are looked up when the file comes
    int32_t place[9];  // where in the file each layer (land, roads, houses ...) stands; -1: the file has no such layer
};
static_assert(offsetof(Square, file) == 0x20 && offsetof(Square, here) == 0x2C && offsetof(Square, known) == 0x38 && offsetof(Square, place) == 0x3C && sizeof(Square) == 0x60);

struct OpenFile { // one place in the list of open files; -1: free
    int64_t handle;
    uint32_t file, unused;
    void* device;
};
static_assert(sizeof(OpenFile) == 24);

struct LooseReader { // the start of the reader of loose files
    void* tables[3];
    uint32_t room, room_too;
    OpenFile* open;
    OpenFile first[kRoom]; // the list it is made with
};
static_assert(offsetof(LooseReader, room) == 0x18 && offsetof(LooseReader, open) == 0x20 && offsetof(LooseReader, first) == 0x28 && sizeof(LooseReader) == 0x25A8);

struct SolidRow { // as in the pack's table
    float low[3], high[3];
    uint32_t kind;
};
static_assert(sizeof(SolidRow) == 28);

struct SolidBox {
    uint64_t number = 0;
    float low = 0.0f, high = 0.0f;
    bool moved = false; // it stands somewhere else now: the whole box counts, not only the heights
    float whole[6]{};   // low corner, high corner
    SolidRow row{}; // what the game is given
};

struct PlaceNote { // what the game knows about one placement file before it reads the file
    uint64_t number;
    uint64_t unused[8]; // names it belongs to, flags
    float corner[4][3]; // wanted from: low, high; what stands there: low, high
};
static_assert(offsetof(PlaceNote, corner) == 0x48);

Allowed g_allowed; // read once at the start, before anything asks
struct OwnMap { // west, south, east, north
    float side[4]{};
    bool known = false;
    float zoom = 0; // how far the big map may zoom out; 0: as the game has it
    float view[4] = {}; // where the middle of the big map may go: west, south, east, north; all 0: as the game has it
    float fog[4] = {};  // the part of the world the map's fog lies on: west, south, width, height; width 0: as the game has it
    float seen = 0;     // how far round oneself the fog lifts, in metres; 0: as the game has it
    int sea = 0;        // so many squares of 512 m farther east lies the grid of the sea; 0: as the game has it
    atlasvi::Outline keep; // the part of the old land that stays as it was, with its parked vehicles
    bool no_missions = false, clean = false; // "S missions off", "S clean 1": the settings "missions" and "clean", written into the map's own list
};

struct PlacementBox {
    uint64_t number = 0;
    float z[4]{};     // wanted from: low, high; what stands there: low, high
    float whole[12]{}; // a file that stands somewhere else now: wanted from (x y z) to (x y z), holds (x y z) to (x y z)
    bool moved = false;
};

// Our changed 3D files, and for each the copy in the pack, as soon as the game has passed it.
struct Pictured {
    std::vector<uint64_t> numbers; // sorted
    std::vector<uint64_t> own;     // pictures every one of our 3D files may use on top of those the pack lists for it
    std::unique_ptr<std::atomic<void*>[]> reader;
    std::unique_ptr<std::atomic<uint64_t>[]> copy;  // the kind << 32 | the handle in the pack
    std::unique_ptr<std::atomic<uint64_t>[]> known; // the game's own number for the file + 1 << 32 | the handle in the pack
    std::unique_ptr<std::atomic<uint64_t>[]> which; // the game's own number for the file + 1 << 32 | its place in numbers
    uint32_t mask = 0;
    // files with a "V" line: exactly these pictures (or, with none named, only our own ones) and nothing of what the pack lists
    struct Exact {
        uint64_t number = 0;
        std::vector<uint64_t> pictures;
    };
    std::vector<Exact> exact; // sorted

    void ready()
    {
        reader = std::make_unique<std::atomic<void*>[]>(numbers.size());
        copy = std::make_unique<std::atomic<uint64_t>[]>(numbers.size());
        uint32_t size = 64;
        while (size < numbers.size() * 4)
            size *= 2;
        known = std::make_unique<std::atomic<uint64_t>[]>(size);
        which = std::make_unique<std::atomic<uint64_t>[]>(size);
        mask = size - 1;
    }
    size_t find(uint64_t number) const noexcept
    {
        const auto at = std::lower_bound(numbers.begin(), numbers.end(), number);
        return at != numbers.end() && *at == number ? static_cast<size_t>(at - numbers.begin()) : SIZE_MAX;
    }
    const Exact* exact_of(uint64_t number) const noexcept
    {
        const auto at = std::lower_bound(exact.begin(), exact.end(), number, [](const Exact& a, uint64_t n) { return a.number < n; });
        return at != exact.end() && at->number == number ? &*at : nullptr;
    }
    void remember(uint32_t file, uint32_t handle, uint32_t index = 0) noexcept
    {
        put(which.get(), file, index); // first, so that whoever finds the handle finds the place too
        put(known.get(), file, handle);
    }
    uint32_t handle_of(uint32_t file) const noexcept { return get(known.get(), file, 0); } // 0: not one of ours
    uint32_t index_of(uint32_t file) const noexcept { return get(which.get(), file, UINT32_MAX); }

private:
    void put(std::atomic<uint64_t>* cells, uint32_t file, uint32_t value) noexcept
    {
        const uint64_t cell = (static_cast<uint64_t>(file) + 1) << 32 | value;
        for (uint32_t i = file * 2654435761u >> 7, n = 0; n <= mask; ++i, ++n) {
            uint64_t old = cells[i & mask].load(std::memory_order_acquire);
            if (old == 0 && cells[i & mask].compare_exchange_strong(old, cell, std::memory_order_acq_rel))
                return;
            if (old >> 32 == cell >> 32) {
                cells[i & mask].store(cell, std::memory_order_release);
                return;
            }
        }
    }
    uint32_t get(const std::atomic<uint64_t>* cells, uint32_t file, uint32_t none) const noexcept
    {
        for (uint32_t i = file * 2654435761u >> 7, n = 0; n <= mask; ++i, ++n) {
            const uint64_t cell = cells[i & mask].load(std::memory_order_acquire);
            if (cell == 0)
                return none;
            if (cell >> 32 == static_cast<uint64_t>(file) + 1)
                return static_cast<uint32_t>(cell);
        }
        return none;
    }
};

// The squares of the map that found no file, and the name each of them asked for.
struct Squares {
    static constexpr uint32_t kPlaces = 1u << 16;
    struct Place {
        std::atomic<const void*> square{nullptr};
        std::atomic<uint64_t> name{0}; // 0: it has its file
    };
    std::unique_ptr<Place[]> places = std::make_unique<Place[]>(kPlaces);
    std::atomic<uint32_t> used{0};

    static uint32_t start(const void* square) noexcept { return static_cast<uint32_t>((reinterpret_cast<uintptr_t>(square) >> 4) * 0x9E3779B97F4A7C15ull >> 40); }
    void remember(const void* square, uint64_t name) noexcept
    {
        for (uint32_t i = start(square), n = 0; n < kPlaces; ++i, ++n) {
            Place& at = places[i % kPlaces];
            const void* there = at.square.load(std::memory_order_acquire);
            if (!there) {
                if (name == 0 || used.load(std::memory_order_relaxed) >= kPlaces / 2)
                    return; // nothing to remember, or full
                if (at.square.compare_exchange_strong(there, square, std::memory_order_acq_rel)) {
                    used.fetch_add(1, std::memory_order_relaxed);
                    there = square;
                }
            }
            if (there == square) {
                at.name.store(name, std::memory_order_release);
                return;
            }
        }
    }
    uint64_t name_of(const void* square) const noexcept // 0: not one of them
    {
        for (uint32_t i = start(square), n = 0; n < kPlaces; ++i, ++n) {
            const Place& at = places[i % kPlaces];
            const void* const there = at.square.load(std::memory_order_acquire);
            if (there == square)
                return at.name.load(std::memory_order_acquire);
            if (!there)
                return 0;
        }
        return 0;
    }
};

// A number of the game that our world keeps at a value of its own: a picture setting the game reads once at its start.
struct Held {
    uint32_t place = 0; // after the start of the program
    float value = 0.0f;
    bool told = false;
};
constexpr uint32_t kHeldFirst = 0x067E2000, kHeldEnd = 0x0ABCE398; // where the program keeps the numbers it changes
constexpr size_t kMostHeld = 64;

struct Plugin {
    const vise_host_api_v1* host = nullptr;
    std::vector<Held> held;
    std::vector<uint64_t> others; // sorted: files of any other kind that are left out, the old roads for one
    Squares squares;
    uint64_t base = 0;
    Pictured pictured;
    std::vector<uint64_t> placements, solids; // sorted
    std::vector<SolidBox> solid_boxes;         // sorted by number
    std::vector<PlacementBox> placement_boxes; // sorted by number
    OwnMap own_map;
    HANDLE places = INVALID_HANDLE_VALUE; // the setting "places": every placement file with its two boxes, for looking things up
    vise_handle_t hook{}, note_hook{}, room_hook{}, count_hook{}, mark_hook{}, map_hook{}, fog_hook{}, shore_hook{};
    vise_handle_t tick{};
    double since = 0.0;
    uint32_t told = 0;
    uint32_t held_again = 0; // how often a held number had to be written
    bool ticking = false;
};

std::atomic<Plugin*> g_plugin{nullptr};
Kind g_kind = nullptr;
Number g_number = nullptr, g_loose_number = nullptr;
Kind g_loose_short = nullptr;
Name g_loose_name = nullptr;
Row g_row = nullptr;
NotePlace g_note_place = nullptr;
Note g_note = nullptr;
Where g_where = nullptr;
Kind g_loose_kind = nullptr;
Make g_make_loose = nullptr;
New g_new = nullptr;
SquareName g_square_name = nullptr;
SquareWant g_square_want = nullptr;
SquareCome g_square_come = nullptr;
std::atomic<uint32_t> g_squares_empty{0}, g_squares_found{0};
std::atomic<uint32_t> g_noted{0}, g_asked{0};
std::atomic<uint32_t> g_solid_boxes{0}, g_placement_boxes{0}, g_places{0}, g_outside{0};
std::atomic<uint32_t> g_left_others{0}, g_other_kind{0xFFFF};
std::atomic<uint32_t> g_left_placements{0}, g_left_solids{0}, g_kept_placements{0}, g_kept_solids{0}, g_numbered{0}, g_short{0};

void log(const Plugin* p, vise_log_level_t level, const char* format, ...) noexcept
{
    if (!p || !p->host) // in the tests
        return;
    char text[1500];
    va_list a;
    va_start(a, format);
    const int n = std::vsnprintf(text, sizeof text, format, a);
    va_end(a);
    if (n > 0)
        p->host->log(p->host->ctx, level, {text, static_cast<uint32_t>(std::min<int>(n, sizeof text - 1))});
}

int digit(char c) noexcept
{
    return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1;
}

// Exactly 16 hexadecimal digits at s, and then no further one.
bool number_at(const char* s, uint64_t& out) noexcept
{
    uint64_t v = 0;
    for (int i = 0; i < 16; ++i) {
        const int d = digit(s[i]);
        if (d < 0)
            return false;
        v = v << 4 | static_cast<uint64_t>(d);
    }
    if (digit(s[16]) >= 0 || v == 0)
        return false;
    out = v;
    return true;
}

// hash_0123456789abcdef or hash_0123456789abcdef_01234567, alone or with an ending such as .zmap; brief: the short number, 0 if there is none
bool number_in_name(const char* name, uint64_t& out, uint32_t& brief) noexcept
{
    brief = 0;
    if (_strnicmp(name, "hash_", 5) != 0 || std::strlen(name) < 21 || !number_at(name + 5, out))
        return false;
    if (name[21] == 0 || name[21] == '.')
        return true;
    if (name[21] != '_')
        return false;
    uint32_t v = 0;
    for (int i = 22; i < 30; ++i) {
        const int d = digit(name[i]);
        if (d < 0)
            return false;
        v = v << 4 | static_cast<uint32_t>(d);
    }
    if ((name[30] != 0 && name[30] != '.') || v == 0)
        return false;
    brief = v;
    return true;
}

// count numbers such as -12.5, a space before each and nothing after the last
bool heights_at(const char* s, float* out, int count) noexcept
{
    for (int i = 0; i < count; ++i) {
        if (*s != ' ')
            return false;
        char* end = nullptr;
        out[i] = std::strtof(s + 1, &end);
        if (end == s + 1 || !(out[i] > -50000.0f && out[i] < 50000.0f))
            return false;
        s = end;
    }
    return *s == 0;
}

// "<place, up to 8 hex digits> <number>"
bool held_at(const char* s, Held& out) noexcept
{
    char* end = nullptr;
    if (!((*s >= '0' && *s <= '9') || (*s >= 'a' && *s <= 'f')))
        return false;
    const unsigned long long place = std::strtoull(s, &end, 16);
    if (end - s > 8 || place < kHeldFirst || place + 4 > kHeldEnd || place % 4 != 0 || !heights_at(end, &out.value, 1))
        return false;
    out.place = static_cast<uint32_t>(place);
    return true;
}

// Writes the held numbers where the game has another one; how many had to be written.
uint32_t hold(std::vector<Held>& held, uint64_t base, void (*tell)(void*, const Held&, float), void* user) noexcept
{
    uint32_t written = 0;
    for (Held& h : held) {
        auto* const at = reinterpret_cast<volatile float*>(static_cast<uintptr_t>(base + h.place));
        const float now = *at;
        if (!h.told) {
            h.told = true;
            tell(user, h, now);
        }
        if (now == h.value)
            continue;
        *at = h.value;
        ++written;
    }
    return written;
}

// two boxes, each a low corner and then a high one
bool boxes_right(const float* v) noexcept
{
    for (int i = 0; i < 3; ++i) {
        if (v[i] > v[i + 3] || v[i + 6] > v[i + 9])
            return false;
    }
    return true;
}

template <class T> void sort_boxes(std::vector<T>& boxes)
{
    std::stable_sort(boxes.begin(), boxes.end(), [](const T& a, const T& b) { return a.number < b.number; });
    boxes.erase(std::unique(boxes.begin(), boxes.end(), [](const T& a, const T& b) { return a.number == b.number; }), boxes.end());
}

template <class T> T* find_box(std::vector<T>& boxes, uint64_t number) noexcept
{
    const auto at = std::lower_bound(boxes.begin(), boxes.end(), number, [](const T& a, uint64_t n) { return a.number < n; });
    return at != boxes.end() && at->number == number ? &*at : nullptr;
}

// " <16 digits>" again and again to the end of the line
// The longest line of a list that is read: 2,048 characters since 1.2.2 (256 before), room for a "V" line with 119 picture numbers. AtlasVI's real roads need about 700.
constexpr size_t kListLine = 2048;
bool pictures_at(const char* text, std::vector<uint64_t>& out)
{
    for (uint64_t v = 0; *text; text += 17) {
        if (*text != ' ' || !number_at(text + 1, v) || v == 0)
            return false;
        out.push_back(v);
    }
    return true;
}

// Left out, one number a line: "m <16 digits>" for a placement file, "b <16 digits>" for a solid; # starts a remark.
// New heights: "B <16 digits> <low> <high>" for a solid, "M <16 digits> <low> <high> <low> <high>" for a placement file
// (first where it is wanted from, then what stands there). "P <16 digits> <12 numbers>": a placement file whose place we use for
// something of our own somewhere else: both boxes whole, low corner and high corner each. "T <16 digits>": a 3D file of ours that needs its pictures.
// "Q <16 digits> <6 numbers>": a solid that stands somewhere else now: its whole box, low corner and high corner.
// "V <16 digits> [<16 digits> ...]": a 3D file of ours that gets exactly the pictures named behind it, or, with none named, only those of the U lines.
// "U <16 digits>": a picture of the game that all our 3D files may use, whatever the pack lists for them.
// "K <west> <south> <east> <north>": the land of the map: a placement file whose things all stand outside of it is never wanted.
// "F <place in the program, hex> <number>": a picture setting of the game that is held at this value.
// "R <16 digits>": a file of any other kind that is left out (a square of the old road net).
// "A <x> <y>": the next corner of the part of the old land that stays as it was, with its parked vehicles (outline.hpp).
// "S missions off", "S clean 1": the settings "missions" and "clean" (no_missions.hpp), said by the map itself, so that every copy of the map has them.
// Returns how many lines it could not read.
uint32_t parse(const char* text, size_t size, std::vector<uint64_t>& placements, std::vector<uint64_t>& solids, std::vector<SolidBox>& solid_boxes,
    std::vector<PlacementBox>& placement_boxes, std::vector<uint64_t>& pictured, OwnMap* own_map = nullptr, std::vector<uint64_t>* own_pictures = nullptr, std::vector<Held>* held = nullptr, std::vector<uint64_t>* others = nullptr,
    std::vector<Pictured::Exact>* exact = nullptr)
{
    uint32_t bad = 0;
    for (size_t i = 0; i < size;) {
        size_t end = i;
        while (end < size && text[end] != '\n')
            ++end;
        size_t stop = end;
        while (stop > i && (text[stop - 1] == '\r' || text[stop - 1] == ' '))
            --stop;
        if (stop > i && text[i] != '#') {
            char line[kListLine]{}; // a longer line is not read
            uint64_t v = 0;
            if (stop - i < sizeof line)
                std::memcpy(line, text + i, stop - i);
            SolidBox solid;
            PlacementBox placement;
            const bool numbered = line[0] != 0 && line[1] == ' ' && number_at(line + 2, v);
            if (numbered && (line[0] == 'm' || line[0] == 'b' || line[0] == 'T') && line[18] == 0) {
                (line[0] == 'm' ? placements : line[0] == 'b' ? solids : pictured).push_back(v);
            } else if (Pictured::Exact one_exact; numbered && exact && line[0] == 'V' && pictures_at(line + 18, one_exact.pictures)) {
                one_exact.number = v;
                exact->push_back(std::move(one_exact));
                pictured.push_back(v);
            } else if (numbered && own_pictures && line[0] == 'U' && line[18] == 0 && v != 0 && own_pictures->size() < kMostOwnPictures) {
                if (std::find(own_pictures->begin(), own_pictures->end(), v) == own_pictures->end())
                    own_pictures->push_back(v);
            } else if (numbered && line[0] == 'B' && heights_at(line + 18, &solid.low, 2) && solid.low <= solid.high) {
                solid.number = v;
                solid_boxes.push_back(solid);
            } else if (numbered && line[0] == 'Q' && heights_at(line + 18, solid.whole, 6) && solid.whole[0] <= solid.whole[3] && solid.whole[1] <= solid.whole[4] && solid.whole[2] <= solid.whole[5]) {
                solid.number = v;
                solid.moved = true;
                solid.low = solid.whole[2];
                solid.high = solid.whole[5];
                solid_boxes.push_back(solid);
            } else if (numbered && line[0] == 'M' && heights_at(line + 18, placement.z, 4) && placement.z[0] <= placement.z[1] && placement.z[2] <= placement.z[3]) {
                placement.number = v;
                placement_boxes.push_back(placement);
            } else if (numbered && line[0] == 'P' && heights_at(line + 18, placement.whole, 12) && boxes_right(placement.whole)) {
                placement.number = v;
                placement.moved = true;
                placement_boxes.push_back(placement);
            } else if (OwnMap one; own_map && line[0] == 'K' && line[1] == ' ' && heights_at(line + 1, one.side, 4) && one.side[0] < one.side[2] && one.side[1] < one.side[3]) {
                one.zoom = own_map->zoom;
                std::copy_n(own_map->view, 4, one.view);
                std::copy_n(own_map->fog, 4, one.fog);
                one.seen = own_map->seen;
                one.sea = own_map->sea;
                one.keep = own_map->keep;
                one.no_missions = own_map->no_missions;
                one.clean = own_map->clean;
                *own_map = one;
                own_map->known = true;
            } else if (float corner[2]{}; own_map && line[0] == 'A' && line[1] == ' ' && heights_at(line + 1, corner, 2)) {
                own_map->keep.add(corner[0], corner[1]);
            } else if (float side[4]{}; own_map && line[0] == 'G' && line[1] == ' ' && heights_at(line + 1, side, 4) && side[0] < side[2] && side[1] < side[3]) {
                std::copy_n(side, 4, own_map->view);
            } else if (float fog[5]{}; own_map && line[0] == 'E' && line[1] == ' ' && heights_at(line + 1, fog, 5) && fog[2] > 0 && fog[3] > 0 && fog[4] >= 0) {
                std::copy_n(fog, 4, own_map->fog);
                own_map->seen = fog[4];
            } else if (float zoom = 0; own_map && line[0] == 'Z' && line[1] == ' ' && heights_at(line + 1, &zoom, 1) && zoom >= 0.01f && zoom <= 0.5f) {
                own_map->zoom = zoom;
            } else if (float squares = 0; own_map && line[0] == 'W' && line[1] == ' ' && heights_at(line + 1, &squares, 1) && squares >= -20 && squares <= 20 && squares == static_cast<float>(static_cast<int>(squares))) {
                own_map->sea = static_cast<int>(squares);
            } else if (Held one_held; held && line[0] == 'F' && line[1] == ' ' && held->size() < kMostHeld && held_at(line + 2, one_held)) {
                held->push_back(one_held);
            } else if (numbered && others && line[0] == 'R' && line[18] == 0) {
                others->push_back(v);
            } else if (own_map && !std::strcmp(line, "S missions off")) {
                own_map->no_missions = true;
            } else if (own_map && !std::strcmp(line, "S clean 1")) {
                own_map->clean = true;
            } else {
                ++bad;
            }
        }
        i = end + 1;
    }
    for (auto* list : {&placements, &solids, &pictured}) {
        std::sort(list->begin(), list->end());
        list->erase(std::unique(list->begin(), list->end()), list->end());
    }
    if (exact) {
        std::stable_sort(exact->begin(), exact->end(), [](const auto& a, const auto& b) { return a.number < b.number; });
        exact->erase(std::unique(exact->begin(), exact->end(), [](const auto& a, const auto& b) { return a.number == b.number; }), exact->end());
    }
    sort_boxes(solid_boxes);
    sort_boxes(placement_boxes);
    return bad;
}

uint32_t on_kind(void* self, uint32_t handle) noexcept
{
    const uint32_t kind = g_kind(self, handle);
    const Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (!p || kind == kNoKind)
        return kind;
    if (kind != kPlacement && kind != kSolid) {
        if (!p->others.empty() && std::binary_search(p->others.begin(), p->others.end(), g_number(self, handle))) {
            g_other_kind.store(kind, std::memory_order_relaxed);
            g_left_others.fetch_add(1, std::memory_order_relaxed);
            return kNoKind;
        }
        // a 3D file we have changed: this is its copy in the pack
        if (const size_t i = p->pictured.numbers.empty() ? SIZE_MAX : p->pictured.find(g_number(self, handle)); i != SIZE_MAX) {
            p->pictured.reader[i].store(self, std::memory_order_release);
            p->pictured.copy[i].store(static_cast<uint64_t>(kind) << 32 | handle, std::memory_order_release);
        }
        return kind;
    }
    const auto& list = kind == kPlacement ? p->placements : p->solids;
    const bool out = std::binary_search(list.begin(), list.end(), g_number(self, handle));
    (kind == kPlacement ? (out ? g_left_placements : g_kept_placements) : (out ? g_left_solids : g_kept_solids)).fetch_add(1, std::memory_order_relaxed);
    return out ? kNoKind : kind;
}

Ahead g_ahead; // the map's files are looked over ahead of the game
uint64_t on_loose_number(void* self, uint32_t handle) noexcept
{
    g_ahead.wanted();
    char name[0x110] = "";
    uint64_t number = 0;
    uint32_t brief = 0;
    g_loose_name(self, handle, name, 0x100, 0);
    if (number_in_name(name, number, brief)) {
        g_numbered.fetch_add(1, std::memory_order_relaxed);
        return number;
    }
    return g_loose_number(self, handle);
}

uint32_t on_loose_short(void* self, uint32_t handle) noexcept
{
    g_ahead.wanted();
    char name[0x110] = "";
    uint64_t number = 0;
    uint32_t brief = 0;
    g_loose_name(self, handle, name, 0x100, 0);
    if (number_in_name(name, number, brief) && brief != 0) {
        g_short.fetch_add(1, std::memory_order_relaxed);
        return brief;
    }
    return g_loose_short(self, handle);
}

// The game asks for a file's row in one of its pack's tables: for the box of a solid of ours it gets the new heights.
const void* on_row(void* self, uint64_t table, uint32_t handle) noexcept
{
    const void* const row = g_row(self, table, handle);
    Plugin* const p = table == kSolidBoxes && row ? g_plugin.load(std::memory_order_acquire) : nullptr;
    if (!p || p->solid_boxes.empty())
        return row;
    SolidBox* const box = find_box(p->solid_boxes, g_number(self, handle));
    if (!box)
        return row;
    SolidRow ours;
    std::memcpy(&ours, row, sizeof ours);
    if (g_solid_boxes.fetch_add(1, std::memory_order_relaxed) < 3)
        log(p, VISE_LOG_INFO, "solid %016llx: x %.1f to %.1f, y %.1f to %.1f, was %.1f to %.1f m high, now %.1f to %.1f", static_cast<unsigned long long>(box->number), ours.low[0],
            ours.high[0], ours.low[1], ours.high[1], ours.low[2], ours.high[2], box->low, box->high);
    if (box->moved) {
        std::memcpy(ours.low, box->whole, sizeof ours.low);
        std::memcpy(ours.high, box->whole + 3, sizeof ours.high);
    }
    ours.low[2] = box->low;
    ours.high[2] = box->high;
    box->row = ours; // stays where it is: the game reads it right after this
    return &box->row;
}

// Puts the new place or the new heights of one of our placement files into what the game knows about it. False: not one of ours.
bool right_place(PlaceNote& note, std::vector<PlacementBox>& boxes) noexcept
{
    const PlacementBox* const box = find_box(boxes, note.number);
    if (!box)
        return false;
    if (box->moved)
        std::memcpy(note.corner, box->whole, sizeof note.corner);
    else
        for (int c = 0; c < 4; ++c)
            note.corner[c][2] = box->z[c];
    return true;
}

// A placement file whose things all stand outside the map's land: its place becomes a spot deep under the far sea where nobody comes.
bool far_away(PlaceNote& note, const OwnMap& own_map) noexcept
{
    const float* const low = note.corner[2];
    const float* const high = note.corner[3];
    if (!own_map.known || !(low[0] <= high[0]) || !(low[1] <= high[1]))
        return false;
    if (high[0] >= own_map.side[0] && low[0] <= own_map.side[2] && high[1] >= own_map.side[1] && low[1] <= own_map.side[3])
        return false;
    static constexpr float nowhere[4][3] = {{-14000.f, -14000.f, -3000.f}, {-13999.f, -13999.f, -2999.f}, {-14000.f, -14000.f, -3000.f}, {-13999.f, -13999.f, -2999.f}};
    std::memcpy(note.corner, nowhere, sizeof note.corner);
    return true;
}

void* on_note_place(void* note, uint64_t number, void* values, const void* row, const void* row_too) noexcept
{
    void* const result = g_note_place(note, number, values, row, row_too);
    Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (p && note) {
        g_places.fetch_add(1, std::memory_order_relaxed);
        PlaceNote& place = *static_cast<PlaceNote*>(note);
        float old[4][3];
        std::memcpy(old, place.corner, sizeof old);
        const bool ours = place.number == number && find_box(p->placement_boxes, number);
        const bool out = place.number == number && !ours && far_away(place, p->own_map);
        if (out)
            g_outside.fetch_add(1, std::memory_order_relaxed);
        if (p->places != INVALID_HANDLE_VALUE) {
            char line[256];
            const int n = std::snprintf(line, sizeof line, "%016llx %c %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f %.1f\n", static_cast<unsigned long long>(number), ours ? 'o' : out ? 'x' : '-', old[0][0], old[0][1],
                old[0][2], old[1][0], old[1][1], old[1][2], old[2][0], old[2][1], old[2][2], old[3][0], old[3][1], old[3][2]);
            DWORD written = 0;
            if (n > 0 && n < static_cast<int>(sizeof line))
                WriteFile(p->places, line, static_cast<DWORD>(n), &written, nullptr);
        }
        if (place.number == number && right_place(place, p->placement_boxes) && g_placement_boxes.fetch_add(1, std::memory_order_relaxed) < 6)
            log(p, VISE_LOG_INFO, "placement file %016llx: wanted from %.0f %.0f %.0f to %.0f %.0f %.0f, holds %.1f %.1f %.1f to %.1f %.1f %.1f; now %.0f %.0f %.0f to %.0f %.0f %.0f, holds %.1f %.1f %.1f to %.1f %.1f %.1f",
                static_cast<unsigned long long>(number), old[0][0], old[0][1], old[0][2], old[1][0], old[1][1], old[1][2], old[2][0], old[2][1], old[2][2], old[3][0], old[3][1], old[3][2], place.corner[0][0],
                place.corner[0][1], place.corner[0][2], place.corner[1][0], place.corner[1][1], place.corner[1][2], place.corner[2][0], place.corner[2][1], place.corner[2][2], place.corner[3][0],
                place.corner[3][1], place.corner[3][2]);
    }
    return result;
}

thread_local bool t_noting = false; // the file this thread is signing in is one of ours, and we have pictures for it
namespace more { bool is_reader(const void* reader) noexcept; bool is_set(uint32_t number) noexcept; void tick(Plugin* p) noexcept; } // more_files.inl: further sets of loose files

// A file is being signed in. For a loose file of ours the game looks into the pack that holds the game's own copy.
void on_note(uint32_t file, uint32_t handle, void* reader) noexcept
{
    Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (p && !p->pictured.numbers.empty() && reader && ((handle >> 16 == 0 && *static_cast<const uint64_t*>(reader) == p->base + kLooseTable) || more::is_reader(reader))) {
        const uint64_t number = on_loose_number(reader, handle);
        const size_t i = p->pictured.find(number);
        const uint64_t copy = i == SIZE_MAX ? 0 : p->pictured.copy[i].load(std::memory_order_acquire);
        void* const pack = i == SIZE_MAX ? nullptr : p->pictured.reader[i].load(std::memory_order_acquire);
        if (pack && copy >> 32 == g_loose_kind(reader, handle)) {
            const uint32_t there = static_cast<uint32_t>(copy);
            if (g_noted.fetch_add(1, std::memory_order_relaxed) < 3)
                log(p, VISE_LOG_INFO, "3D file %016llx (kind %u, number %u in the game) gets the pictures of its copy at %08x", static_cast<unsigned long long>(number), static_cast<uint32_t>(copy >> 32),
                    file & 0x0FFFFFFF, there);
            p->pictured.remember(file & 0x0FFFFFFF, there, static_cast<uint32_t>(i));
            const Pictured::Exact* const e = p->pictured.exact_of(number);
            t_noting = !p->pictured.own.empty() || (e && !e->pictures.empty());
            g_note(file, there, pack);
            t_noting = false;
            return;
        }
    }
    g_note(file, handle, reader);
}

// The list the game fills: how many fit, how many are in it, and where they are.
struct PictureList {
    uint32_t room, count;
    uint64_t* first;
};
using Fill = void (*)(void* reader, uint32_t handle, PictureList* list);
Fill g_fill = nullptr;
using Count = uint32_t (*)(void* reader, uint32_t handle);
Count g_count = nullptr;
std::atomic<uint32_t> g_none{0};            // how many files of ours were asked for although the pack lists no pictures for its copy
std::atomic<uint32_t> g_exact{0};           // how many lists were exactly ours
std::atomic<uint32_t> g_longer{0};          // how many lists got our pictures
thread_local bool t_ours = false;           // the file this thread is asking for is one of ours
thread_local const Pictured::Exact* t_exact = nullptr; // and it has a list of its own
thread_local uint64_t t_pictures[kLongestList];

// The function that asks goes on only when the place it was told lies in a pack that is open, and the pack lists pictures for it. (For most new
// pieces it does not.) A piece whose list is all ours needs no special pack: any place that answers will do, its own list is thrown away.
constexpr uint64_t kReaderOf = 0x04EFC9F0, kReaders = 0x098D4B30;
using ReaderOf = void* (*)(void* readers, uint32_t handle);
std::atomic<uint32_t> g_good[16]{};                                    // places that answered lately, of any file of the game: packs open and close
std::atomic<uint32_t> g_good_next{0};
void keep_good(uint32_t handle) noexcept
{
    for (const auto& g : g_good)
        if (const uint32_t h = g.load(std::memory_order_relaxed); h != 0 && h >> 16 == handle >> 16)
            return; // the same pack is known already
    g_good[g_good_next.fetch_add(1, std::memory_order_relaxed) % std::size(g_good)].store(handle, std::memory_order_relaxed);
}
std::atomic<uint32_t> g_closed{0}, g_not_pack{0}, g_empty{0}, g_stood_in{0}; // why a place did not answer, and how often another one stood in

uint32_t (*g_answers)(uint64_t base, uint32_t handle) = nullptr; // set with the hooks; the tests put their own here
uint32_t answers(uint64_t base, uint32_t handle) noexcept // 0 = yes, 1 = nothing open there, 2 = no pack, 3 = no pictures
{
    void* const reader = (handle & 0xFFFF) == 0xFFFF ? nullptr : reinterpret_cast<ReaderOf>(static_cast<uintptr_t>(base + kReaderOf))(*reinterpret_cast<void**>(static_cast<uintptr_t>(base + kReaders)), handle);
    if (!reader)
        return 1;
    using Type = uint32_t (*)(void*);
    if ((*reinterpret_cast<Type* const*>(reader))[0x1D8 / 8](reader) != 9)
        return 2;
    return g_count(reader, handle) != 0 ? 0 : 3;
}

// Only the function that asks for the pictures of a file calls this one to learn where the file is.
uint32_t* where_for_pictures(uint32_t* handle, uint32_t file) noexcept
{
    g_where(handle, file);
    t_ours = false;
    t_exact = nullptr;
    const Plugin* const p = *handle >> 16 == 0 || more::is_set(*handle >> 16) ? g_plugin.load(std::memory_order_acquire) : nullptr;
    if (!p && g_answers && (*handle & 0xFFFF) != 0xFFFF)
        if (const Plugin* const any = g_plugin.load(std::memory_order_acquire); any && g_answers(any->base, *handle) == 0)
            keep_good(*handle);
    if (const uint32_t there = p && p->pictured.mask ? p->pictured.handle_of(file & 0x0FFFFFFF) : 0) {
        *handle = there;
        t_ours = true;
        if (const uint32_t i = p->pictured.exact.empty() ? UINT32_MAX : p->pictured.index_of(file & 0x0FFFFFFF); i < p->pictured.numbers.size())
            t_exact = p->pictured.exact_of(p->pictured.numbers[i]);
        g_asked.fetch_add(1, std::memory_order_relaxed);
        if (g_answers) {
            const uint32_t why = g_answers(p->base, there);
            if (why == 0) {
                keep_good(there);
            } else {
                const uint32_t n = (why == 1 ? g_closed : why == 2 ? g_not_pack : g_empty).fetch_add(1, std::memory_order_relaxed);
                uint32_t good = 0;
                for (const auto& g : g_good)
                    if (const uint32_t h = g.load(std::memory_order_relaxed); h != 0 && g_answers(p->base, h) == 0) {
                        good = h;
                        break;
                    }
                if (n < 3)
                    log(p, VISE_LOG_INFO, "3D file number %u in the game: its copy at %08x %s; standing in: %08x", file & 0x0FFFFFFF, there, why == 1 ? "is in a pack that is not open" : why == 2 ? "is not in a pack" : "has no pictures", good);
                if (t_exact && good) {
                    *handle = good;
                    g_stood_in.fetch_add(1, std::memory_order_relaxed);
                }
            }
        }
    }
    return handle;
}

// Right after that, in the same thread: the pack writes the pictures of the file into a list on the stack. For a file of ours the list goes on
// in a place of our own, with our pictures behind the pack's.
bool add_pictures(PictureList* list, const std::vector<uint64_t>& own, uint64_t* place, size_t room) noexcept
{
    if (!list || !list->first || own.empty() || list->count + own.size() > room)
        return false;
    std::memcpy(place, list->first, list->count * sizeof(uint64_t));
    uint32_t n = list->count;
    for (const uint64_t v : own)
        if (std::find(place, place + n, v) == place + n)
            place[n++] = v;
    list->first = place;
    list->count = n;
    return true;
}

using Marked = bool (*)(uint32_t file);
Marked g_marked = nullptr;
std::atomic<uint32_t> g_mark_has{0}, g_mark_lacks{0}; // files of ours that are being loaded: with the mark, and without it

// A file is being loaded: does it have pictures to ask for? One of ours always does.
bool marked_for_pictures(uint32_t file) noexcept
{
    if (g_marked(file)) {
        if (const Plugin* const p = g_plugin.load(std::memory_order_acquire); p && p->pictured.mask && p->pictured.handle_of(file & 0x0FFFFFFF))
            g_mark_has.fetch_add(1, std::memory_order_relaxed);
        return true;
    }
    Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (!p || !p->pictured.mask || p->pictured.own.empty() || !p->pictured.handle_of(file & 0x0FFFFFFF))
        return false;
    if (g_mark_lacks.fetch_add(1, std::memory_order_relaxed) < 4)
        log(p, VISE_LOG_INFO, "3D file number %u in the game is ours and carries no mark for pictures: they are asked for all the same", file & 0x0FFFFFFF);
    return true;
}

// How many pictures the pack lists for a file. For one of ours never "none": the list we hand over later holds our own ones.
uint32_t count_pictures(void* reader, uint32_t handle) noexcept
{
    const uint32_t n = g_count(reader, handle);
    if (n != 0)
        return n;
    if (t_noting)
        return 1;
    if (!t_ours)
        return 0;
    const Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (!(t_exact && !t_exact->pictures.empty()) && !(p && !p->pictured.own.empty()))
        return 0;
    g_none.fetch_add(1, std::memory_order_relaxed);
    return 1;
}

void fill_pictures(void* reader, uint32_t handle, PictureList* list) noexcept
{
    const uint32_t before = t_ours && t_exact && list ? list->count : 0;
    g_fill(reader, handle, list);
    if (!t_ours)
        return;
    t_ours = false;
    if (const Pictured::Exact* const e = t_exact) {
        t_exact = nullptr;
        if (list && list->count >= before) {
            list->count = before; // what the pack lists for the old file is not wanted
            if (!e->pictures.empty()) {
                if (add_pictures(list, e->pictures, t_pictures, kLongestList))
                    g_exact.fetch_add(1, std::memory_order_relaxed);
                return;
            }
        }
    }
    const Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (p && add_pictures(list, p->pictured.own, t_pictures, kLongestList))
        g_longer.fetch_add(1, std::memory_order_relaxed);
}

// The reader of loose files has just been made, nothing is open yet: it gets a longer list. The game frees it itself in the end.
bool more_room(LooseReader* reader, New take) noexcept
{
    if (!reader || reader->room != kRoom || reader->open != reader->first)
        return false;
    for (const OpenFile& f : reader->first)
        if (f.handle != -1)
            return false;
    auto* const list = static_cast<OpenFile*>(take(sizeof(OpenFile) * kMoreRoom));
    if (!list)
        return false;
    for (uint32_t i = 0; i < kMoreRoom; ++i)
        list[i] = {-1, 0, 0, nullptr};
    reader->open = list;
    reader->room = reader->room_too = kMoreRoom;
    return true;
}

void* on_make_loose(void* self) noexcept
{
    void* const made = g_make_loose(self);
    if (const Plugin* const p = g_plugin.load(std::memory_order_acquire)) {
        const bool more = more_room(static_cast<LooseReader*>(made), g_new);
        log(p, more ? VISE_LOG_INFO : VISE_LOG_WARN, more ? "room for %u loose files open at once (the game's own list has %u)" : "NO MORE ROOM: the list of open files is not the one it knows (%u, %u)", kMoreRoom, kRoom);
    }
    return made;
}

// A square of the map is told the name of its file and looks it up.
bool on_square_name(void* square, uint64_t name) noexcept
{
    const bool found = g_square_name(square, name);
    if (Plugin* const p = g_plugin.load(std::memory_order_acquire)) {
        p->squares.remember(square, found ? 0 : name);
        if (!found)
            g_squares_empty.fetch_add(1, std::memory_order_relaxed);
    }
    return found;
}

// A square of the map is wanted: if it found no file when the map was made, it looks again. An empty square of ours does the
// looking, because the game's function also wipes what the square knows about who wants it.
uint64_t on_square_want(void* square, bool want, uint32_t who) noexcept
{
    auto* const file = reinterpret_cast<volatile LONG*>(&static_cast<Square*>(square)->file);
    if (want && (static_cast<uint32_t>(*file) & kNoFile) == kNoFile) {
        Plugin* const p = g_plugin.load(std::memory_order_acquire);
        if (const uint64_t name = p ? p->squares.name_of(square) : 0) {
            Square other{};
            if (g_square_name(&other, name)) {
                InterlockedExchange(file, static_cast<LONG>(other.file));
                p->squares.remember(square, 0);
                if (g_squares_found.fetch_add(1, std::memory_order_relaxed) < 3)
                    log(p, VISE_LOG_INFO, "a square of the map has its file now: %016llx, number %u in the game", static_cast<unsigned long long>(name), other.file & kNoFile);
            }
        }
    }
    return g_square_want(square, want, who);
}

// A square of the map asks whether its file has come. When a file comes for the first time, the square looks up where in it each layer stands, and keeps these places for good: in the game's own world the file
// of a square never changes. Here it does, when another map or a new Save goes into the running game, and the new file may have fewer layers. The old place then lay beyond the end of its list, and the game
// stopped as soon as the corner map showed that square (until 1.2.5). So the places are looked up anew each time a file comes. As long as it is not there, nobody draws from it.
uint64_t on_square_come(void* square, const void* layers) noexcept
{
    if (auto* const q = static_cast<Square*>(square); !*static_cast<const volatile uint8_t*>(&q->here))
        q->known = 0;
    return g_square_come(square, layers);
}

// One page close to the game's code with a jump to a function of ours: a call of the game reaches 2 GB only.
void* jump_near(uint64_t code, void* ours) noexcept
{
    constexpr uint64_t step = 0x10000;
    for (uint64_t at = (code & ~(step - 1)) + step; at < code + 0x70000000;) {
        MEMORY_BASIC_INFORMATION m{};
        if (!VirtualQuery(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), &m, sizeof m))
            return nullptr;
        const uint64_t end = reinterpret_cast<uintptr_t>(m.BaseAddress) + m.RegionSize;
        if (m.State == MEM_FREE && end >= at + 4096) {
            if (auto* const page = static_cast<uint8_t*>(VirtualAlloc(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), 4096, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE))) {
                const uint8_t jump[6] = {0xFF, 0x25, 0, 0, 0, 0}; // to the address that follows
                std::memcpy(page, jump, sizeof jump);
                std::memcpy(page + sizeof jump, &ours, sizeof ours);
                DWORD before = 0;
                if (VirtualProtect(page, 4096, PAGE_EXECUTE_READ, &before))
                    return page;
                VirtualFree(page, 0, MEM_RELEASE);
                return nullptr;
            }
            at += step;
            continue;
        }
        at = std::max(at + step, (end + step - 1) & ~(step - 1));
    }
    return nullptr;
}

// Lets one call in the game's code go to a function of ours, only if it goes where it is expected to go.
bool redirect(uint64_t call, uint64_t expected, void* ours) noexcept
{
    __try {
        const uint32_t in = static_cast<uint32_t>(call % 8); // the whole call has to lie in one piece of eight bytes, to be changed in one go
        if (in > 3)
            return false;
        auto* const at = reinterpret_cast<volatile LONG64*>(static_cast<uintptr_t>(call - in));
        const LONG64 old = *at;
        uint8_t code[8];
        std::memcpy(code, &old, sizeof code);
        int32_t way = 0;
        std::memcpy(&way, code + in + 1, sizeof way);
        if (code[in] != 0xE8 || call + 5 + static_cast<int64_t>(way) != expected)
            return false;
        void* const jump = jump_near(call, ours);
        const int64_t reach = static_cast<int64_t>(reinterpret_cast<uintptr_t>(jump)) - static_cast<int64_t>(call + 5);
        way = static_cast<int32_t>(reach);
        if (!jump || way != reach)
            return false;
        std::memcpy(code + in + 1, &way, sizeof way);
        LONG64 now = 0;
        std::memcpy(&now, code, sizeof now);
        void* const place = reinterpret_cast<void*>(static_cast<uintptr_t>(call - in));
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(place, 8, PAGE_EXECUTE_READWRITE, &before))
            return false;
        const bool done = InterlockedCompareExchange64(at, now, old) == old;
        VirtualProtect(place, 8, before, &unused);
        FlushInstructionCache(GetCurrentProcess(), place, 8);
        return done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Puts a function of ours into one slot of a table, only if the slot holds the function this was made for.
bool put(uint64_t slot, uint64_t expected, void* ours) noexcept
{
    __try {
        auto* const at = reinterpret_cast<void**>(static_cast<uintptr_t>(slot));
        if (*at != reinterpret_cast<void*>(static_cast<uintptr_t>(expected)))
            return false;
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(at, sizeof *at, PAGE_READWRITE, &before))
            return false;
        const bool done = InterlockedCompareExchangePointer(at, ours, reinterpret_cast<void*>(static_cast<uintptr_t>(expected))) == reinterpret_cast<void*>(static_cast<uintptr_t>(expected));
        VirtualProtect(at, sizeof *at, before, &unused);
        return done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Lets the big map's camera see farther, only if the line is the one this was made for.
bool set_sight(uint64_t line, float far_away) noexcept
{
    __try {
        auto* const place = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(line));
        if (std::memcmp(place, kSightLineIs, sizeof kSightLineIs) != 0)
            return false;
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(place, sizeof kSightLineIs, PAGE_EXECUTE_READWRITE, &before))
            return false;
        std::memcpy(place + 4, &far_away, sizeof far_away);
        VirtualProtect(place, sizeof kSightLineIs, before, &unused);
        FlushInstructionCache(GetCurrentProcess(), place, sizeof kSightLineIs);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Changes the one number in the line that says how far the big map zooms out, only if the line is the one this was made for.
bool set_zoom(uint64_t line, float zoom) noexcept
{
    __try {
        auto* const place = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(line));
        if (std::memcmp(place, kZoomLineIs, sizeof kZoomLineIs) != 0)
            return false;
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(place, sizeof kZoomLineIs, PAGE_EXECUTE_READWRITE, &before))
            return false;
        std::memcpy(place + 6, &zoom, sizeof zoom);
        VirtualProtect(place, sizeof kZoomLineIs, before, &unused);
        FlushInstructionCache(GetCurrentProcess(), place, sizeof kZoomLineIs);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The sea lies in 60 x 68 squares of 512 m. Where they begin (x -19456) and end (11264) is written into the program in fifteen places: who fills them, who draws them, who draws the plain
// rectangles outside of them, who asks in which square a place lies. Outside of the squares the water near the viewer is as smooth as glass, and a map of one's own may reach beyond their east edge:
// then they lie some squares farther east (the "W" line). Every place is looked at before the first one is changed.
struct SeaPlace {
    uint32_t rva;
    int32_t is;
    int32_t way; // 1: an edge, goes east with the grid; -1: what is added to a place before it becomes the number of its square
    bool real;   // written as a float
};
constexpr SeaPlace kSeaPlaces[] = {
    {0x051328B4, -19456, 1, false}, {0x051328B9, -18944, 1, false},                                 // filled from the list
    {0x04E5F9B1, -19456, 1, false}, {0x04E5F9B6, -18944, 1, false}, {0x02624B80, -19968, 1, false}, // drawn
    {0x0508740D, -19456, 1, false}, {0x050875A9, -19456, 1, false}, {0x05087621, -19456, 1, false}, // the rectangles outside, west
    {0x050874AE, 11264, 1, false}, {0x05087528, 11264, 1, false}, {0x05087565, 11264, 1, false},    // and east
    {0x055B307C, 0x030D8C00, -1, false}, {0x055B3081, 0x030D8DFF, -1, false},                       // the square of a place
    {0x06164288, -19456, 1, true}, {0x061644E0, 11264, 1, true},
};
int32_t sea_number(const SeaPlace& s, int squares) noexcept
{
    const int32_t v = s.is + s.way * 512 * squares;
    return s.real ? std::bit_cast<int32_t>(static_cast<float>(v)) : v;
}
bool move_sea(uint64_t base, int from, int to) noexcept
{
    __try {
        for (const SeaPlace& s : kSeaPlaces)
            if (int32_t now = 0; std::memcpy(&now, reinterpret_cast<const void*>(static_cast<uintptr_t>(base + s.rva)), 4), now != sea_number(s, from))
                return false;
        for (const SeaPlace& s : kSeaPlaces) {
            void* const place = reinterpret_cast<void*>(static_cast<uintptr_t>(base + s.rva));
            const int32_t v = sea_number(s, to);
            DWORD before = 0, unused = 0;
            if (!VirtualProtect(place, 4, PAGE_EXECUTE_READWRITE, &before))
                return false;
            std::memcpy(place, &v, 4);
            VirtualProtect(place, 4, before, &unused);
            FlushInstructionCache(GetCurrentProcess(), place, 4);
        }
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// Lets the picture of the map reach as far as this zoom shows, only if the line and its number are the ones this was made for.
bool set_reach(uint64_t line, uint64_t number, float zoom) noexcept
{
    __try {
        auto* const place = reinterpret_cast<float*>(static_cast<uintptr_t>(number));
        if (std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(line)), kReachLineIs, sizeof kReachLineIs) != 0 || *place != kReachIs || !(zoom >= 0.01f))
            return false;
        const float reach = 270.0f / zoom;
        if (reach <= kReachIs)
            return true;
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(place, sizeof *place, PAGE_READWRITE, &before))
            return false;
        *place = reach;
        VirtualProtect(place, sizeof *place, before, &unused);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// The big map's camera is moved: the game limits the place to what it takes for the map's sides. Our own sides go in before that.
constexpr uint64_t kMapPlace = 0x022C76A0;
constexpr uint8_t kMapPlaceStart[] = {0x41, 0x57, 0x41, 0x56, 0x41, 0x54, 0x56, 0x57, 0x53, 0x48, 0x83, 0xEC, 0x68, 0xC5, 0xF8, 0x29, 0x7C, 0x24, 0x50};
using MapPlace = void* (*)(uint8_t* camera, float* out, const float* in);
MapPlace g_map_place = nullptr;

// The big map in the menu gives its camera a box for the middle and a smallest zoom of its own. Only exactly those numbers are changed, so the
// corner map and every other user of the camera stay as they are.
constexpr float kMenuBox[4] = {-12286.f, -9854.f, 5118.f, 13182.f}, kMenuLeast = 0.04f;
bool widen_map(uint8_t* s, const OwnMap& own_map) noexcept
{
    __try {
        float box[4]; // west, south, east, north
        std::memcpy(box, s + 0x2E0, 8);
        std::memcpy(box + 2, s + 0x2F0, 8);
        bool done = false;
        if (own_map.view[0] < own_map.view[2] && std::memcmp(box, kMenuBox, sizeof box) == 0) {
            std::memcpy(s + 0x2E0, own_map.view, 8);
            std::memcpy(s + 0x2F0, own_map.view + 2, 8);
            done = true;
        }
        float own, least;
        std::memcpy(&own, s + 0x44C, 4);
        std::memcpy(&least, s + 0x3A4, 4);
        if (own_map.zoom > 0 && own == kMenuLeast) {
            std::memcpy(s + 0x44C, &own_map.zoom, 4);
            if (least == kMenuLeast)
                std::memcpy(s + 0x3A4, &own_map.zoom, 4);
            done = true;
        }
        return done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// And back: a camera that carries these numbers of ours gets the game's own again, so that others can go in.
bool narrow_map(uint8_t* s, const OwnMap& own_map) noexcept
{
    __try {
        float box[4], own, least;
        std::memcpy(box, s + 0x2E0, 8);
        std::memcpy(box + 2, s + 0x2F0, 8);
        std::memcpy(&own, s + 0x44C, 4);
        std::memcpy(&least, s + 0x3A4, 4);
        bool done = false;
        if (std::memcmp(box, own_map.view, sizeof box) == 0) {
            std::memcpy(s + 0x2E0, kMenuBox, 8);
            std::memcpy(s + 0x2F0, kMenuBox + 2, 8);
            done = true;
        }
        if (own_map.zoom > 0 && own == own_map.zoom) {
            std::memcpy(s + 0x44C, &kMenuLeast, 4);
            if (least == own_map.zoom)
                std::memcpy(s + 0x3A4, &kMenuLeast, 4);
            done = true;
        }
        return done;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// AtlasVI's editor may ask for another border of the big map while the game runs: event "atlasvi:border", {"on":1,"west":..,"south":..,"east":..,"north":..,"zoom":..} or
// {"on":0} for ours again. The event comes on another thread than the map's: the numbers are copied as a whole.
struct Border { bool on = false; float view[4]{}, zoom = 0; };
std::mutex g_border_lock;
vise_handle_t g_border_hook{};
Border g_border_asked;
std::atomic<uint32_t> g_border_turn{0};
bool number_of(std::string_view t, const char* name, float& out)
{
    const size_t i = t.find(name);
    if (i == t.npos)
        return false;
    const size_t c = t.find(':', i);
    const size_t d = c == t.npos ? c : t.find_first_not_of(" \t", c + 1);
    if (d == t.npos)
        return false;
    const auto got = std::from_chars(t.data() + d, t.data() + t.size(), out);
    return got.ec == std::errc{} && std::isfinite(out);
}
bool read_border(std::string_view t, Border& b)
{
    float on = 0;
    if (!number_of(t, "\"on\"", on))
        return false;
    b = {};
    if (on == 0)
        return true;
    b.on = true;
    return number_of(t, "\"west\"", b.view[0]) && number_of(t, "\"south\"", b.view[1]) && number_of(t, "\"east\"", b.view[2]) && number_of(t, "\"north\"", b.view[3]) && number_of(t, "\"zoom\"", b.zoom)
        && b.view[0] < b.view[2] && b.view[1] < b.view[3] && std::fabs(b.view[0]) <= 131072.f && std::fabs(b.view[1]) <= 131072.f && std::fabs(b.view[2]) <= 131072.f && std::fabs(b.view[3]) <= 131072.f && b.zoom >= .01f && b.zoom <= .1f;
}
void VISE_CALL on_border(void* user, vise_str_view_t, vise_str_view_t payload)
{
    Border b;
    if (!read_border({payload.data ? payload.data : "", payload.data ? static_cast<size_t>(payload.len) : 0}, b)) {
        static std::atomic<uint32_t> times{0};
        if (times.fetch_add(1) < 5)
            log(static_cast<Plugin*>(user), VISE_LOG_WARN, "atlasvi:border not understood, or numbers out of reach: nothing changed");
        return;
    }
    const std::lock_guard<std::mutex> hold(g_border_lock);
    if (b.on == g_border_asked.on && b.zoom == g_border_asked.zoom && std::equal(b.view, b.view + 4, g_border_asked.view))
        return;
    g_border_asked = b;
    g_border_turn.fetch_add(1, std::memory_order_release);
}
// The two places that say how far the map zooms out and how far its picture reaches; only when the code there is the one this was made for.
void set_far(uint64_t line, uint64_t reach_line, uint64_t reach, float zoom) noexcept
{
    __try {
        auto* const z = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(line));
        if (std::memcmp(z, kZoomLineIs, 6) != 0 || std::memcmp(reinterpret_cast<const void*>(static_cast<uintptr_t>(reach_line)), kReachLineIs, sizeof kReachLineIs) != 0)
            return;
        DWORD before = 0, unused = 0;
        if (VirtualProtect(z, sizeof kZoomLineIs, PAGE_EXECUTE_READWRITE, &before)) {
            std::memcpy(z + 6, &zoom, sizeof zoom);
            VirtualProtect(z, sizeof kZoomLineIs, before, &unused);
            FlushInstructionCache(GetCurrentProcess(), z, sizeof kZoomLineIs);
        }
        auto* const far_ = reinterpret_cast<float*>(static_cast<uintptr_t>(reach));
        if (VirtualProtect(far_, sizeof *far_, PAGE_READWRITE, &before)) {
            *far_ = 270.0f / zoom > kReachIs ? 270.0f / zoom : kReachIs;
            VirtualProtect(far_, sizeof *far_, before, &unused);
        }
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

// The map's fog: this function reads its settings once, when a game starts. It opens the file in a way that finds no loose copy, so our
// numbers go in right after it, before the game makes the fog out of them.
constexpr uint64_t kFogRead = 0x01B158C0;
constexpr uint8_t kFogReadStart[] = {0x56, 0x57, 0x53, 0x48, 0x81, 0xEC, 0x30, 0x01, 0x00, 0x00, 0x48, 0x89, 0xCE, 0x48, 0x8D, 0x15};
using FogRead = void (*)(uint8_t* fog);
FogRead g_fog_read = nullptr;
constexpr size_t kFogBox = 0x78, kFogLayers = 0xC8, kFogLayerCount = 0xD0, kFogLoaded = 0xF0, kFogLayer = 0x24;

// A map that shows nothing but itself (the setting "bare_map"): the game's icons and painted areas are kept away; the player's arrow and a waypoint of the player's own stay. The map's fog
// is left alone, and how far it lifts stays the game's own number, whatever the list says: that is a matter of the editor's settings. The part of the world the fog lies on comes from the list.
bool g_bare_map = false;
void read_bare(std::wstring_view text) { g_bare_map = text == L"1" || text == L"2"; } // 2: the same (an older way to write it)
OwnMap fog_numbers(OwnMap own_map) { if (g_bare_map) own_map.seen = 0; return own_map; }
// What the story pack brings along for the old land by itself is left out there too (old_lists.hpp).
void leave_old_lists(std::vector<uint64_t>& others)
{
    others.insert(others.end(), std::begin(atlasvi::kOldScenes), std::end(atlasvi::kOldScenes));
    others.insert(others.end(), std::begin(atlasvi::kOldEffects), std::end(atlasvi::kOldEffects));
    others.insert(others.end(), std::begin(atlasvi::kOldDances), std::end(atlasvi::kOldDances));
    std::sort(others.begin(), others.end());
    others.erase(std::unique(others.begin(), others.end()), others.end());
}
void leave_old_places(std::vector<uint64_t>& placements)
{
    placements.insert(placements.end(), std::begin(atlasvi::kOldPlaces), std::end(atlasvi::kOldPlaces));
    placements.insert(placements.end(), std::begin(atlasvi::kOldLand), std::end(atlasvi::kOldLand));
    placements.insert(placements.end(), std::begin(atlasvi::kOldBlockers), std::end(atlasvi::kOldBlockers));
    std::sort(placements.begin(), placements.end());
    placements.erase(std::unique(placements.begin(), placements.end()), placements.end());
}
void leave_old_solids(std::vector<uint64_t>& solids)
{
    solids.insert(solids.end(), std::begin(atlasvi::kOldLandSolids), std::end(atlasvi::kOldLandSolids));
    std::sort(solids.begin(), solids.end());
    solids.erase(std::unique(solids.begin(), solids.end()), solids.end());
}

// The settings as they were read: the box, and for every layer how far one sees (its second to sixth number). Returns how many layers got ours.
int change_fog(uint8_t* fog, const OwnMap& own_map) noexcept
{
    __try {
        if (!fog[kFogLoaded] || own_map.fog[2] <= 0)
            return -1;
        std::memcpy(fog + kFogBox, own_map.fog, sizeof own_map.fog);
        uint8_t* first = nullptr;
        uint16_t count = 0;
        std::memcpy(&first, fog + kFogLayers, 8);
        std::memcpy(&count, fog + kFogLayerCount, 2);
        if (own_map.seen <= 0 || !first || count > 16)
            return 0;
        const float mine[5] = {own_map.seen, 1.f, 1.f, own_map.seen, 1.f};
        for (int i = 0; i < count; ++i)
            std::memcpy(first + i * kFogLayer + 4, mine, sizeof mine);
        return count;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return -2;
    }
}

void on_fog_read(uint8_t* fog) noexcept
{
    g_fog_read(fog);
    if (const Plugin* const p = g_plugin.load(std::memory_order_acquire)) {
        const OwnMap own_map = fog_numbers(p->own_map);
        const int n = change_fog(fog, own_map);
        log(p, n >= 0 ? VISE_LOG_INFO : VISE_LOG_WARN, "the map's fog: %s, %d layers see %.0f m (0: as the game has it)", n >= 0 ? "it lies on our part of the world" : n == -1 ? "ITS SETTINGS WERE NOT READ" : "ITS SETTINGS LOOK STRANGE", n, own_map.seen);
    }
}

void* on_map_place(uint8_t* camera, float* out, const float* in) noexcept
{
    // Which numbers the camera gets: the editor's while it asks for some, else the map's own. What was put before is taken out first.
    static OwnMap put{}, asked{}; // only the thread that draws the map comes here
    static uint32_t turn = 0;
    static bool edited = false;
    if (const uint32_t t = g_border_turn.load(std::memory_order_acquire); t != turn) {
        const std::lock_guard<std::mutex> hold(g_border_lock);
        turn = t;
        edited = g_border_asked.on;
        std::copy_n(g_border_asked.view, 4, asked.view);
        asked.zoom = g_border_asked.zoom;
    }
    if (const Plugin* const me = g_plugin.load(std::memory_order_acquire)) {
        const OwnMap& ours = me->own_map;
        const OwnMap& w = edited ? asked : ours;
        if (!std::equal(w.view, w.view + 4, put.view) || w.zoom != put.zoom) {
            if (put.zoom > 0)
                (void)narrow_map(camera, put);
            if (edited || (put.zoom > 0 && ours.zoom > 0))
                set_far(me->base + kZoomLine, me->base + kReachLine, me->base + kReach, w.zoom);
            put = w;
        }
        static std::atomic<uint32_t> times{0};
        const auto now = [camera](size_t off) { float v; std::memcpy(&v, camera + off, 4); return static_cast<double>(v); };
        if (widen_map(camera, w) && times.fetch_add(1, std::memory_order_relaxed) < 12)
            log(me, VISE_LOG_INFO, "the big map%s: its middle may go from %.0f %.0f to %.0f %.0f, smallest zoom %.4f (in the camera now: %.4f, %.4f)", edited ? " (the editor's border)" : "", w.view[0], w.view[1], w.view[2], w.view[3], w.zoom, now(0x44C), now(0x3A4));
    }
    return g_map_place(camera, out, in);
}

std::atomic<uint32_t> g_own_files{0}, g_own_streams{0}; // how often the game opened a picture file of ours

namespace missions { void tick(Plugin* p, double dt) noexcept; } // no_missions.inl
namespace sounds { void tick(Plugin* p, double dt) noexcept; } // old_sounds.inl
void VISE_CALL tick(void* user, double dt) noexcept
{
    auto* const p = static_cast<Plugin*>(user);
    missions::tick(p, dt);
    sounds::tick(p, dt);
    more::tick(p);
    if (!p->held.empty())
        p->held_again += hold(p->held, p->base, [](void* who, const Held& h, float was) { log(static_cast<Plugin*>(who), VISE_LOG_INFO, "setting at %x: the game had %g, held at %g", h.place, was, h.value); }, p);
    p->since += dt;
    if (p->since < 5.0)
        return;
    p->since = 0.0;
    const uint32_t lp = g_left_placements.load(), ls = g_left_solids.load(), kp = g_kept_placements.load(), ks = g_kept_solids.load(), nn = g_numbered.load(), sn = g_short.load();
    const uint32_t bs = g_solid_boxes.load(), bp = g_placement_boxes.load(), pn = g_noted.load(), pa = g_asked.load(), se = g_squares_empty.load(), sf = g_squares_found.load();
    const uint32_t of = g_own_files.load(), os = g_own_streams.load();
    const uint32_t lo = g_left_others.load();
    const uint32_t sum = lp + ls + kp + ks + nn + sn + bs + bp + pn + pa + se + sf + of + os + lo;
    if (sum == p->told)
        return;
    p->told = sum;
    if (!p->others.empty() || !p->held.empty())
        log(p, VISE_LOG_INFO, "files of other kinds left out: %u of %zu (kind %x); settings held: %zu, written %u times", lo, p->others.size(), g_other_kind.load(), p->held.size(), p->held_again);
    log(p, VISE_LOG_INFO, "left out: %u placement files and %u solids (the list has %zu and %zu); kept: %u and %u; files that carry their number as a name, asked: %u, for the short one: %u; new heights given: %u of %zu solids, %u of %zu placement files; %u of %u placement files stand outside the map's land and are never wanted; 3D files with their pictures: %u of %zu, asked for %u times, %u times with ours on top, %u times where the pack had none, %u times exactly ours, loaded with the mark %u and without %u, copies not open %u, not in a pack %u, without pictures %u, another stood in %u; squares of the map without a file: %u, found later: %u; picture files of ours opened: %u and %u times",
        lp, ls, p->placements.size(), p->solids.size(), kp, ks, nn, sn, bs, p->solid_boxes.size(), bp, p->placement_boxes.size(), g_outside.load(std::memory_order_relaxed), g_places.load(std::memory_order_relaxed), pn, p->pictured.numbers.size(), pa, g_longer.load(std::memory_order_relaxed), g_none.load(std::memory_order_relaxed), g_exact.load(std::memory_order_relaxed), g_mark_has.load(std::memory_order_relaxed), g_mark_lacks.load(std::memory_order_relaxed), g_closed.load(std::memory_order_relaxed), g_not_pack.load(std::memory_order_relaxed), g_empty.load(std::memory_order_relaxed), g_stood_in.load(std::memory_order_relaxed), se, sf, of, os);
}

// Our own copies of the game's picture files: the name without its folder, and where ours lies.
struct OwnFile {
    wchar_t name[96];
    wchar_t path[520];
};
constexpr uint64_t kImportCreateFile = 0x06793900, kImportFactory = 0x06793FB8; // where the game keeps the two functions it opens files with
constexpr GUID kFactoryId = {0x62959D11, 0xD45F, 0x4884, {0xA0, 0xA3, 0xF7, 0x86, 0x2E, 0xA2, 0x43, 0xAE}};
constexpr size_t kSlotOpen = 4; // "open a file" in the factory's table

using CreateFileFn = HANDLE(WINAPI*)(LPCWSTR, DWORD, DWORD, LPSECURITY_ATTRIBUTES, DWORD, DWORD, HANDLE);
using FactoryFn = HRESULT (*)(const GUID*, void**);
using OpenFn = HRESULT (*)(void*, const wchar_t*, const GUID*, void**);
std::vector<OwnFile> g_own;
CreateFileFn g_create_file = nullptr;
OpenFn g_open = nullptr;

// Our copy of this file, or nullptr. A path that is ours already stays as it is.
const wchar_t* own_path(const wchar_t* path) noexcept
{
    if (!path)
        return nullptr;
    const wchar_t* name = path;
    for (const wchar_t* c = path; *c; ++c)
        if (*c == L'\\' || *c == L'/')
            name = c + 1;
    for (const OwnFile& f : g_own)
        if (_wcsicmp(name, f.name) == 0)
            return _wcsicmp(path, f.path) == 0 ? nullptr : f.path;
    return nullptr;
}

HANDLE WINAPI on_create_file(LPCWSTR path, DWORD access, DWORD share, LPSECURITY_ATTRIBUTES security, DWORD how, DWORD flags, HANDLE like)
{
    const wchar_t* const ours = (access & (GENERIC_WRITE | GENERIC_ALL)) == 0 && how == OPEN_EXISTING ? own_path(path) : nullptr;
    if (ours) {
        const HANDLE h = g_create_file(ours, access, share, security, how, flags, like);
        if (h != INVALID_HANDLE_VALUE) {
            g_own_files.fetch_add(1, std::memory_order_relaxed);
            return h;
        }
    }
    return g_create_file(path, access, share, security, how, flags, like);
}

HRESULT on_open(void* factory, const wchar_t* path, const GUID* id, void** out)
{
    if (const wchar_t* const ours = own_path(path)) {
        const HRESULT hr = g_open(factory, ours, id, out);
        if (SUCCEEDED(hr)) {
            g_own_streams.fetch_add(1, std::memory_order_relaxed);
            return hr;
        }
    }
    return g_open(factory, path, id, out);
}

// Puts ours into a slot and gives back what was there (nullptr if it could not).
void* swap_slot(void** slot, void* ours) noexcept
{
    __try {
        DWORD before = 0, unused = 0;
        if (!*slot || !VirtualProtect(slot, sizeof *slot, PAGE_READWRITE, &before))
            return nullptr;
        void* const old = InterlockedExchangePointer(slot, ours);
        VirtualProtect(slot, sizeof *slot, before, &unused);
        return old;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

void* factory_of(void** import) noexcept
{
    __try {
        void* factory = nullptr;
        return *import && SUCCEEDED(reinterpret_cast<FactoryFn>(*import)(&kFactoryId, &factory)) ? factory : nullptr;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return nullptr;
    }
}

// The picture files of the folder (name.ttpf); returns how many.
size_t find_own(const wchar_t* folder, std::vector<OwnFile>& out)
{
    wchar_t mask[520];
    if (_snwprintf_s(mask, _TRUNCATE, L"%s\\*.ttpf", folder) < 0)
        return 0;
    WIN32_FIND_DATAW d{};
    const HANDLE h = FindFirstFileW(mask, &d);
    if (h == INVALID_HANDLE_VALUE)
        return 0;
    do {
        OwnFile f{};
        if (!(d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) && wcslen(d.cFileName) < 96 && wcscpy_s(f.name, d.cFileName) == 0 &&
            _snwprintf_s(f.path, _TRUNCATE, L"%s\\%s", folder, d.cFileName) > 0)
            out.push_back(f);
    } while (FindNextFileW(h, &d));
    FindClose(h);
    return out.size();
}

bool read_file(const wchar_t* path, std::vector<char>& out)
{
    const HANDLE f = CreateFileW(path, GENERIC_READ, FILE_SHARE_READ, nullptr, OPEN_EXISTING, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE)
        return false;
    LARGE_INTEGER size{};
    bool ok = GetFileSizeEx(f, &size) && size.QuadPart < (64LL << 20);
    if (ok) {
        out.resize(static_cast<size_t>(size.QuadPart));
        DWORD got = 0;
        ok = out.empty() || (ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &got, nullptr) && got == out.size());
    }
    CloseHandle(f);
    return ok;
}

// The settings of a file "AtlasVILoader.ini" beside the plugin: one "name = value" a line; everything else in it is passed over.
bool ini_value(std::string_view all, std::string_view name, std::string_view& out)
{
    const auto trim = [](std::string_view s) {
        while (!s.empty() && (s.front() == ' ' || s.front() == '\t')) s.remove_prefix(1);
        while (!s.empty() && (s.back() == ' ' || s.back() == '\t' || s.back() == '\r')) s.remove_suffix(1);
        return s;
    };
    if (all.starts_with("\xEF\xBB\xBF")) all.remove_prefix(3); // some editors begin a file with this mark
    while (!all.empty()) {
        const size_t end = std::min(all.find('\n'), all.size());
        const std::string_view line = all.substr(0, end);
        all.remove_prefix(std::min(end + 1, all.size()));
        const size_t is = line.find('=');
        if (is == line.npos) continue;
        const std::string_view key = trim(line.substr(0, is));
        if (key.size() != name.size() || _strnicmp(key.data(), name.data(), name.size()) != 0) continue;
        out = trim(line.substr(is + 1));
        return !out.empty();
    }
    return false;
}

// A setting: from the surroundings the game was started in (ATLASVI_LOADER_<NAME>), else from AtlasVILoader.ini beside this plugin (<name> = ...). A path in that file may be given from the
// plugin's own folder on ("..\\mods\\mymap\\heights.txt"). Returns the length, 0: not set.
DWORD setting(const char* name, wchar_t* out, DWORD room, bool is_path)
{
    wchar_t key[64] = L"ATLASVI_LOADER_";
    size_t k = std::wcslen(key);
    for (const char* c = name; *c && k < 63; ++c) key[k++] = static_cast<wchar_t>(*c >= 'a' && *c <= 'z' ? *c - 32 : *c);
    key[k] = 0;
    if (const DWORD n = GetEnvironmentVariableW(key, out, room)) return n;
    out[0] = 0;
    HMODULE me = nullptr;
    wchar_t path[600]{};
    if (!GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&setting), &me)) return 0;
    const DWORD length = GetModuleFileNameW(me, path, 580);
    wchar_t* const slash = length && length < 580 ? std::wcsrchr(path, L'\\') : nullptr;
    wchar_t* const dot = slash ? std::wcsrchr(slash, L'.') : nullptr;
    if (!dot || wcscpy_s(dot, 5, L".ini") != 0) return 0;
    std::vector<char> text;
    std::string_view value;
    if (!read_file(path, text) || !ini_value({text.data(), text.size()}, name, value)) return 0;
    wchar_t wide[1024];
    const int n = MultiByteToWideChar(CP_UTF8, 0, value.data(), static_cast<int>(value.size()), wide, 1023);
    if (n <= 0) return 0;
    wide[n] = 0;
    const bool from_here = is_path && wide[0] != L'\\' && wide[0] != L'/' && wide[1] != L':';
    slash[1] = 0;
    const int all = _snwprintf_s(out, room, _TRUNCATE, L"%s%s", from_here ? path : L"", wide);
    if (all <= 0) out[0] = 0;
    return all > 0 ? static_cast<DWORD>(all) : 0;
}
vise_str_view_t view(const char* t) { return {t, std::strlen(t)}; }
#include "no_missions.hpp"
#include "bare_map.inl"
#include "no_missions.inl"
#include "old_sound_areas.hpp"
#include "old_sounds.inl"
#include "more_files.inl"

void told_ahead(size_t files, uint32_t bad, double seconds) noexcept
{
    if (const Plugin* const p = g_plugin.load(std::memory_order_acquire)) log(p, bad ? VISE_LOG_WARN : VISE_LOG_INFO, "the map's %zu files were looked over ahead of the game in %.1f s (%u could not be opened)", files, seconds, bad);
}

} // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info)
{
    if (!host || !info || host->size < offsetof(vise_host_api_v1, target_image) + sizeof(host->target_image) || host->abi_major != VISE_ABI_MAJOR || !host->log ||
        !host->register_tick || !host->unregister_tick || !host->target_image)
        return VISE_ERR_ABI_MISMATCH;
    static constexpr char name[] = "AtlasVI Loader", author[] = "jazzuui";
    info->size = sizeof(*info);
    info->abi_major = VISE_ABI_MAJOR;
    info->abi_minor = 0;
    info->name = {name, sizeof name - 1};
    info->version = {kVersion, sizeof kVersion - 1};
    info->author = {author, sizeof author - 1};
    if (g_plugin.load(std::memory_order_acquire))
        return VISE_ERR_ALREADY_REGISTERED;
    auto* const p = new (std::nothrow) Plugin();
    if (!p)
        return VISE_ERR_OUT_OF_MEMORY;
    p->host = host;

    static wchar_t path[1024];
    const DWORD length = setting("list", path, 1024, true);
    if (length == 0 || length >= 1024) {
        log(p, VISE_LOG_INFO, "v%s: no list was named, the map stays as it is", kVersion);
        delete p;
        return VISE_OK;
    }
    std::vector<char> text;
    if (!read_file(path, text)) {
        log(p, VISE_LOG_WARN, "v%s does nothing: the list could not be read (error %lu)", kVersion, GetLastError());
        delete p;
        return VISE_OK;
    }
    const uint32_t bad = parse(text.data(), text.size(), p->placements, p->solids, p->solid_boxes, p->placement_boxes, p->pictured.numbers, &p->own_map, &p->pictured.own, &p->held, &p->others, &p->pictured.exact);
    std::sort(p->others.begin(), p->others.end());
    if (wchar_t beside[1024]; wcscpy_s(beside, path) == 0) {
        wchar_t* const slash = std::wcsrchr(beside, L'\\');
        wchar_t* const last = slash ? slash + 1 : beside;
        std::vector<char> where;
        if (wcscpy_s(last, 1024 - static_cast<size_t>(last - beside), L"vehicles.txt") == 0 && read_file(beside, where)) {
            const uint32_t wrong = g_allowed.read({where.data(), where.size()});
            log(p, wrong ? VISE_LOG_WARN : VISE_LOG_INFO, "vehicles.txt: vehicles may be on %zu road points and %zu placed things (%u lines not understood)", g_allowed.roads(), g_allowed.boxes(), wrong);
        }
    }
    (void)g_ahead.begin(path, &told_ahead);
    wchar_t bare[8]{};
    const DWORD bare_length = setting("bare_map", bare, 8, false);
    read_bare({bare, bare_length < 8 ? bare_length : 0});
    if (g_bare_map) leave_old_lists(p->others), leave_old_places(p->placements), leave_old_solids(p->solids);
    wchar_t no_missions[8]{};
    const DWORD no_missions_length = setting("missions", no_missions, 8, false);
    missions::read({no_missions, no_missions_length < 8 ? no_missions_length : 0});
    if (p->own_map.no_missions) missions::g_off = true; // said by the map's own list
    wchar_t clean[8]{};
    const DWORD clean_length = setting("clean", clean, 8, false);
    missions::read_clean({clean, clean_length < 8 ? clean_length : 0});
    if (p->own_map.clean) missions::g_clean = true;
    if (!g_bare_map) missions::g_clean = false; // only a bare map can be clean
    (void)setting("story_note", missions::g_story_note, 519, true); // where the save's story, in per cent, is written for whoever started the game
    wchar_t load_scene[8]{};
    const DWORD load_scene_length = setting("load_scene", load_scene, 8, false);
    if (load_scene_length && load_scene_length < 8) missions::read_scene({load_scene, load_scene_length});
    wchar_t old_sounds[8]{};
    const DWORD old_sounds_length = setting("old_sounds", old_sounds, 8, false);
    sounds::read({old_sounds, old_sounds_length < 8 ? old_sounds_length : 0});
    if (g_bare_map && !sounds::g_keep && !sounds::start(host)) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S OWN SOUNDS CANNOT BE SWITCHED OFF");
    static wchar_t places[1024];
    const DWORD places_length = setting("places", places, 1024, true);
    if (places_length > 0 && places_length < 1024)
        p->places = CreateFileW(places, FILE_APPEND_DATA, FILE_SHARE_READ, nullptr, CREATE_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    vise_target_image_info_v1 image{};
    image.size = sizeof image;
    if (host->target_image(host->ctx, &image) != VISE_OK || image.base_address == 0 || image.coff_timestamp != kTitleStamp) {
        log(p, VISE_LOG_WARN, "v%s does nothing: this is not the version of the game it knows", kVersion);
        delete p;
        return VISE_OK;
    }
    p->base = image.base_address;
    const auto at = [p](uint64_t rva) { return static_cast<uintptr_t>(p->base + rva); };
    g_kind = reinterpret_cast<Kind>(at(kPackKind));
    g_number = reinterpret_cast<Number>(at(kPackNumber));
    g_loose_number = reinterpret_cast<Number>(at(kLooseNumber));
    g_loose_short = reinterpret_cast<Kind>(at(kLooseShort));
    g_loose_name = reinterpret_cast<Name>(at(kLooseName));
    g_row = reinterpret_cast<Row>(at(kPackRow));
    g_where = reinterpret_cast<Where>(at(kWhere));
    g_loose_kind = reinterpret_cast<Kind>(at(kLooseKind));
    g_fill = reinterpret_cast<Fill>(at(kFill));
    if (!p->pictured.numbers.empty())
        p->pictured.ready();

    // The module stays loaded for the life of the game: its tables point here from now on.
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_PIN, reinterpret_cast<LPCWSTR>(&on_kind), &self);
    g_plugin.store(p, std::memory_order_release);
    const bool leaves = put(at(kPackTable + kSlotKind), at(kPackKind), reinterpret_cast<void*>(&on_kind));
    const bool numbers = put(at(kLooseTable + kSlotNumber), at(kLooseNumber), reinterpret_cast<void*>(&on_loose_number)) &&
        put(at(kLooseTable + kSlotShort), at(kLooseShort), reinterpret_cast<void*>(&on_loose_short));
    const char* heights = "no new heights in the list";
    bool raised = true;
    if (!p->solid_boxes.empty() || !p->placement_boxes.empty() || p->own_map.known || p->places != INVALID_HANDLE_VALUE) {
        raised = put(at(kPackTable + kSlotRow), at(kPackRow), reinterpret_cast<void*>(&on_row));
        vise_hook_desc_v1 desc{};
        desc.size = sizeof desc;
        desc.target_rva = kNotePlace;
        desc.detour = reinterpret_cast<void*>(&on_note_place);
        desc.original = reinterpret_cast<void**>(&g_note_place);
        desc.expected = kNotePlaceStart;
        desc.expected_len = sizeof kNotePlaceStart;
        if (host->size < offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) || !host->register_hook || !hook::set(host, kName, desc, &p->hook))
            raised = false;
        heights = raised ? "the game gets the new heights" : "NEW HEIGHTS NOT IN PLACE";
    }
    const bool hooks = host->size >= offsetof(vise_host_api_v1, unregister_hook) + sizeof(host->unregister_hook) && host->register_hook;
    if (g_bare_map && !sounds::g_keep) { // the old land's shore lines are not loaded (old_sounds.inl)
        vise_hook_desc_v1 shore{};
        shore.size = sizeof shore;
        shore.target_rva = sounds::kShoreLoad;
        shore.detour = reinterpret_cast<void*>(&sounds::on_shore_load);
        shore.original = reinterpret_cast<void**>(&sounds::g_shore_load);
        shore.expected = sounds::kShoreLoadStart;
        shore.expected_len = sizeof sounds::kShoreLoadStart;
        sounds::g_shores = hooks && hook::set(host, kName, shore, &p->shore_hook);
        if (!sounds::g_shores) log(p, VISE_LOG_WARN, "bare map: THE OLD LAND'S SHORE LINES CANNOT BE HELD BACK: no hook");
    }
#ifdef ATLASVI_TRACE
    { vise_hook_desc_v1 d{}; d.size = sizeof d; d.target_rva = bare::kTouch; d.detour = reinterpret_cast<void*>(&bare::on_touch); d.original = reinterpret_cast<void**>(&bare::g_touch); d.expected = bare::kTouchIs; d.expected_len = sizeof bare::kTouchIs; log(p, VISE_LOG_INFO, "TRACE: %s", hooks && hook::set(host, kName, d, &bare::g_touch_hook) ? "on" : "NO HOOK"); }
    (void)AddVectoredExceptionHandler(1, &bare::on_fault);
    log(p, VISE_LOG_INFO, "TRACE: the frame's order %s", hooks && bare::start_line(host) ? "is written down" : "CANNOT BE WRITTEN DOWN");
#endif
    const char* pictures = "no 3D files in the list";
    if (!p->pictured.numbers.empty()) {
        vise_hook_desc_v1 desc{};
        desc.size = sizeof desc;
        desc.target_rva = kNotePictures;
        desc.detour = reinterpret_cast<void*>(&on_note);
        desc.original = reinterpret_cast<void**>(&g_note);
        desc.expected = kNotePicturesStart;
        desc.expected_len = sizeof kNotePicturesStart;
        const bool noted = hooks && hook::set(host, kName, desc, &p->note_hook);
        const bool asked = noted && redirect(at(kWhereCall), at(kWhere), reinterpret_cast<void*>(&where_for_pictures));
        pictures = asked ? "they get their pictures from the pack" : noted ? "PICTURES NOT IN PLACE: the call is not the one it knows" : "PICTURES NOT IN PLACE: no hook";
        raised = raised && asked;
        if (asked && !p->pictured.own.empty()) {
            const bool more = redirect(at(kFillCall), at(kFill), reinterpret_cast<void*>(&fill_pictures));
            log(p, more ? VISE_LOG_INFO : VISE_LOG_WARN, "%zu pictures of the game for all our 3D files: %s", p->pictured.own.size(), more ? "they are added to every list" : "NOT IN PLACE: the call is not the one it knows");
            vise_hook_desc_v1 count{};
            count.size = sizeof count;
            count.target_rva = kCount;
            count.detour = reinterpret_cast<void*>(&count_pictures);
            count.original = reinterpret_cast<void**>(&g_count);
            count.expected = kCountStart;
            count.expected_len = sizeof kCountStart;
            vise_hook_desc_v1 mark{};
            mark.size = sizeof mark;
            mark.target_rva = kMarked;
            mark.detour = reinterpret_cast<void*>(&marked_for_pictures);
            mark.original = reinterpret_cast<void**>(&g_marked);
            mark.expected = kMarkedStart;
            mark.expected_len = sizeof kMarkedStart;
            const bool marks = more && hook::set(host, kName, mark, &p->mark_hook);
            log(p, marks ? VISE_LOG_INFO : VISE_LOG_WARN, "the mark for pictures: %s", marks ? "every file of ours counts as marked" : "NOT IN PLACE: no hook");
            const bool counted = more && hook::set(host, kName, count, &p->count_hook);
            g_answers = counted ? &answers : nullptr;
            log(p, counted ? VISE_LOG_INFO : VISE_LOG_WARN, "files whose copy in the pack has no pictures: %s", counted ? "they get ours too" : "THEY STAY WITHOUT: no hook");
        }
    }
    if (host->subscribe_event && p->own_map.zoom > 0 && host->subscribe_event(host->ctx, view("atlasvi:border"), &on_border, p, &g_border_hook) == VISE_OK)
        log(p, VISE_LOG_INFO, "the big map's border: the editor may set it");
    if (p->own_map.sea) {
        const bool moved = move_sea(at(0), 0, p->own_map.sea);
        log(p, moved ? VISE_LOG_INFO : VISE_LOG_WARN, "the squares of the sea lie %d m farther east than the game's own: %s", 512 * p->own_map.sea, moved ? "in place" : "NOT IN PLACE: a number is not the one it knows");
    }
    if (p->own_map.zoom > 0) {
        const bool wide = set_zoom(at(kZoomLine), p->own_map.zoom);
        const bool reach = set_reach(at(kReachLine), at(kReach), p->own_map.zoom);
        const bool sight = set_sight(at(kSightLine), kSight);
        log(p, sight ? VISE_LOG_INFO : VISE_LOG_WARN, "the big map's camera sees %.0f m far (the game's own: 30000): %s", static_cast<double>(kSight), sight ? "in place" : "NOT IN PLACE: the line is not the one it knows");
        log(p, reach ? VISE_LOG_INFO : VISE_LOG_WARN, "the picture of the map's fog reaches as far as that zoom shows: %s", reach ? "in place" : "NOT IN PLACE: not the line or the number it knows");
        vise_hook_desc_v1 place{};
        place.size = sizeof place;
        place.target_rva = kMapPlace;
        place.detour = reinterpret_cast<void*>(&on_map_place);
        place.original = reinterpret_cast<void**>(&g_map_place);
        place.expected = kMapPlaceStart;
        place.expected_len = sizeof kMapPlaceStart;
        if (!hooks || !hook::set(host, kName, place, &p->map_hook))
            log(p, VISE_LOG_WARN, "the big map's camera: no hook");
        log(p, wide ? VISE_LOG_INFO : VISE_LOG_WARN, "the big map zooms out to %.3f (the game's own: 0.100): %s", static_cast<double>(p->own_map.zoom), wide ? "in place" : "NOT IN PLACE: the line is not the one it knows");
    }
    if (p->own_map.fog[2] > 0) {
        vise_hook_desc_v1 fog{};
        fog.size = sizeof fog;
        fog.target_rva = kFogRead;
        fog.detour = reinterpret_cast<void*>(&on_fog_read);
        fog.original = reinterpret_cast<void**>(&g_fog_read);
        fog.expected = kFogReadStart;
        fog.expected_len = sizeof kFogReadStart;
        if (!hooks || !hook::set(host, kName, fog, &p->fog_hook))
            log(p, VISE_LOG_WARN, "the map's fog: no hook");
    }
    static wchar_t second[1024];
    DWORD second_length = setting("more", second, 1024, true);
    // Not named: the folder beside the map's folder that is called like it with ".more" at its end, if there is one. Never a folder inside the map's folder: VISE reads everything
    // in there but "stream" as files that stand in for the game's own, and stops reading at 65,536 files.
    if (second_length == 0 && wcscpy_s(second, path) == 0)
        if (wchar_t* const slash = std::wcsrchr(second, L'\\'); slash && wcscpy_s(slash, 1024 - static_cast<size_t>(slash - second), L".more") == 0)
            second_length = static_cast<DWORD>(std::wcslen(second));
    const bool has_second = second_length > 0 && second_length < 1000 && more::begin(p, second);
    if (has_second)
        log(p, VISE_LOG_INFO, "the map has a second folder of loose files: %ls", second);
    wchar_t more_room[8]{};
    const DWORD more_room_length = setting("more_room", more_room, 8, false);
    if (more_room_length == 3 && _wcsicmp(more_room, L"off") == 0) {
        log(p, VISE_LOG_INFO, "more places for the map's files: switched off, the game's stores stay as they are");
    } else {
        uint32_t files[more::kStoreCount]{}, in_first = 0;
        if (wchar_t first[1024]; wcscpy_s(first, path) == 0) // "stream" beside the list
            if (wchar_t* const slash = std::wcsrchr(first, L'\\'); slash && wcscpy_s(slash + 1, 1024 - static_cast<size_t>(slash + 1 - first), L"stream") == 0)
                more::count_kinds(first, files, &in_first);
        more::g_hand.most = more::most_of_second(in_first);
        if (has_second)
            more::count_kinds(second, files);
        const uint32_t stores = more::room(p, files);
        log(p, stores == more::kStoreCount ? VISE_LOG_INFO : VISE_LOG_WARN, "more places for the map's files: %u of %zu stores are asked for more when the game makes them (.zdd +%u, .ztd +%u, .zhdat +%u, .ztyp +%u; the map's folders hold %u, %u, %u and %u such files)",
            stores, more::kStoreCount, more::g_more[0], more::g_more[1], more::g_more[2], more::g_more[3], files[0], files[1], files[2], files[3]);
    }
    g_new = reinterpret_cast<New>(at(kNew));
    vise_hook_desc_v1 room{};
    room.size = sizeof room;
    room.target_rva = kMakeLoose;
    room.detour = reinterpret_cast<void*>(&on_make_loose);
    room.original = reinterpret_cast<void**>(&g_make_loose);
    room.expected = kMakeLooseStart;
    room.expected_len = sizeof kMakeLooseStart;
    const bool roomy = hooks && hook::set(host, kName, room, &p->room_hook);
    if (!roomy)
        log(p, VISE_LOG_WARN, "NO MORE ROOM: the game keeps its limit of %u loose files open at once", kRoom);
    static wchar_t folder[420];
    const DWORD folder_length = setting("pools", folder, 420, true);
    if (folder_length > 0 && folder_length < 420) {
        std::vector<OwnFile> own;
        find_own(folder, own);
        g_own = own; // before the first call can come in; never changed afterwards
        void** const import = reinterpret_cast<void**>(at(kImportCreateFile));
        void* const factory = g_own.empty() ? nullptr : factory_of(reinterpret_cast<void**>(at(kImportFactory)));
        g_create_file = g_own.empty() ? nullptr : reinterpret_cast<CreateFileFn>(*import);
        const bool files = g_create_file && swap_slot(import, reinterpret_cast<void*>(&on_create_file)) != nullptr;
        void** const open = factory ? *static_cast<void***>(factory) + kSlotOpen : nullptr;
        g_open = open ? reinterpret_cast<OpenFn>(*open) : nullptr;
        const bool streams = g_open && swap_slot(open, reinterpret_cast<void*>(&on_open)) != nullptr;
        log(p, files && streams ? VISE_LOG_INFO : VISE_LOG_WARN, "%zu picture files of our own: %s", g_own.size(),
            files && streams ? "the game opens these instead of its own" : g_own.empty() ? "none found, the ground keeps its colours" : "NOT ALL IN PLACE");
    }
    g_square_name = reinterpret_cast<SquareName>(at(kSquareName));
    g_square_want = reinterpret_cast<SquareWant>(at(kSquareWant));
    g_square_come = reinterpret_cast<SquareCome>(at(kSquareCome));
    if (!put(at(kSquareTable + kSlotSquareName), at(kSquareName), reinterpret_cast<void*>(&on_square_name)) ||
        !put(at(kSquareTable + kSlotSquareWant), at(kSquareWant), reinterpret_cast<void*>(&on_square_want)) ||
        !put(at(kSquareTable + kSlotSquareCome), at(kSquareCome), reinterpret_cast<void*>(&on_square_come)))
        log(p, VISE_LOG_WARN, "NEW PIECES OF THE MAP WILL NOT SHOW: the table of a square is not the one it knows");
    if (g_bare_map)
        log(p, VISE_LOG_INFO, "bare map: %s", !bare::start_bare(p, host) ? "NOT IN PLACE" : "icons and painted areas are kept away, the fog is left alone");
    if (missions::g_clean)
        log(p, VISE_LOG_INFO, "clean map: %s", missions::start(p, host, false, false) ? "nothing of the old land comes into being: its scripts never start and its places are hidden, from the first moment" : "NOT ALL IN PLACE");
    else if (missions::g_off)
        log(p, VISE_LOG_INFO, "no missions: %s", missions::start(p, host, !g_bare_map, !g_bare_map) ? "the old land's missions are held back and the places where they begin are hidden" : "NOT ALL IN PLACE");
    p->ticking = host->register_tick(host->ctx, &tick, p, &p->tick) == VISE_OK;
    log(p, leaves && numbers && raised ? VISE_LOG_INFO : VISE_LOG_WARN, "v%s: %zu placement files and %zu solids are to be left out%s; %s; %s; %zu solids and %zu placement files have new heights: %s; %zu 3D files of our own: %s", kVersion, p->placements.size(), p->solids.size(),
        bad ? " (some lines of the list could not be read)" : "", leaves ? "the game asks here for the kind of a file" : "NOT IN PLACE: the pack reader's table is not the one it knows",
        numbers ? "loose files may carry their number as a name" : "loose files cannot carry a number: the loose reader's table is not the one it knows",
        p->solid_boxes.size(), p->placement_boxes.size(), heights, p->pictured.numbers.size(), pictures);
    return VISE_OK;
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host)
{
    if (g_ahead.running()) g_ahead.stop(); // the game was closed in its first seconds
    Plugin* const p = g_plugin.load(std::memory_order_acquire);
    if (p && p->host == host && p->ticking) {
        for (const vise_handle_t h : {g_border_hook, bare::g_bare_hook, bare::g_swap_hook})
            if (vise_handle_valid(h)) (void)host->unsubscribe_event(host->ctx, h);
        (void)host->unregister_tick(host->ctx, p->tick);
    }
    // The tables keep pointing here and the plugin's memory is kept: the game may still ask.
}
