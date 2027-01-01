// more_files.inl: room for big maps.
//
// 1. Places for files. The game keeps a store for each kind of file and asks once, while it starts, how many places each store gets. The store for sets of 3D pieces (.zdd: all ground of a
//    map) gets 52,700, and the game's own files take 33,170 of them: a map could bring 19,530 new ground files and no more. A file that finds no place is not there in the game, which shows
//    as a hole in the land. The store for sets of pictures (.ztd) has 9,000 places, the one for heights (.zhdat) 1,500. So the stores a map fills get more places: the call that asks
//    is led here, the game is asked as before, and its answer grows.
// 2. Sets of loose files. The game's reader of loose files holds 65,535 files, and the game's own loose files and the map's first folder ("stream", which VISE signs in) share them. But the
//    game numbers a file as set << 16 | place and has room for 12,005 sets, of which its packs use about 3,200, from the lowest number up. So further readers of the same make are set up beside
//    the game's own, each one a set of its own at a high number, and the files of the map's second folder are signed in through them with the game's own functions, as VISE does it for the
//    first set. A reader is our own memory, filled the way the game fills its own, with a copy of the reader's table of functions in which only "which set am I" answers the new number.
//    All other functions of a reader look at the low 16 bits of a file's number only, so they serve any set.
//    The second folder takes new files of the kinds a big map has most of (.zdd, .ztd, .zbn, .zdr). A file that takes the place of one of the game's own belongs into "stream": VISE
//    exchanges those while the packs are opened, before the game can have loaded the old one; here that moment is over (such a file is still exchanged when the game has not loaded its own).
//    Windows looks every file over when it is opened for the first time (see ahead.hpp), so helpers open each file a moment before the game does.
//    While the files are signed in the map's script keeps its black picture up: event "atlasvi:more" {left, all} tells it how far things are; "atlasvi:covered" {on} tells us when it is gone.
#ifndef MORE_FILES_FOLDER
#define MORE_FILES_FOLDER "the map's second folder" // how the log calls it; the plugin MoreFiles, which shares this file, says it its own way
#endif
namespace more {
// ---- 1. places in the stores ----
constexpr uint64_t kAsk = 0x050CEF40; // "how many places does the store of this name get?" (table, how many, name, usual) -> places
struct Store { uint64_t call, store; uint32_t most, spare; const wchar_t* kind; const char* files; };
// The game's own sizes and what its own files take (1.0.2.1): .zdd 52,700 / 33,170, .ztd 9,000 / 975, .zhdat 1,500 / 0 (a map of the usual size brings 1,476), .ztyp 7,500 / 866.
// Solids (.zbn: 100,000 / 6,806), single 3D pieces (.zdr: 172,000 / 46,121) and placement files (.zmap: 187,000 / 6,053) have room enough as they are.
// A place costs 8 bytes of the game's memory for stores (16 for .ztyp): 5 MB for a map with a full second folder. The game has that to spare: it also starts with a .zdd
// store of 4,152,700 places, which is nearly the most a store can count (tried).
// How many places more a store gets: as many as the map's folders hold files of its kind (most of them take the place of one of the game's own and need none, but that cannot be
// told from here), and `spare` for what building adds while the game runs; never more than `most`. A map of the usual size so takes 0.8 MB of the game's memory for stores,
// a map with a full second folder 5 MB.
constexpr Store kStores[] = {
    {0x0227B5F7, 0x0A92E700, 524288, 60000, L".zdd", ".zdd"},  // sets of 3D pieces; the most: as many as a map may bring loose files at all
    {0x0227B4B7, 0x0AB42E88, 60000, 20000, L".ztd", ".ztd"},   // sets of pictures
    {0x05B79C57, 0x08002788, 20000, 3000, L".zhdat", ".zhdat"}, // heights of the land
    {0x05B78F97, 0x07C21AC8, 10000, 3000, L".ztyp", ".ztyp"},  // lists of kinds
};
constexpr size_t kStoreCount = std::size(kStores);
// a store: +0x10 places, +0x44 room and +0x48 used of its list, +0x58 the first free place (kNoneFree: none), +0xA8 "made"
constexpr uint64_t kStorePlaces = 0x10, kStoreRoom = 0x44, kStoreUsed = 0x48, kStoreFree = 0x58, kStoreMade = 0xA8;
constexpr uint32_t kNoneFree = 0xFFFFFFFE, kMostPlaces = 0x3FFFFF; // a store counts in 22 bits
using Ask = uint32_t (*)(void* table, uint32_t count, uint32_t name, uint32_t usual);
Ask g_ask = nullptr;
std::atomic<uint32_t> g_usual[kStoreCount]{}; // what the game itself gave each store
uint32_t g_more[kStoreCount]{};               // how many places more each store is asked for: settled while the plugin is loaded
bool g_led[kStoreCount]{};
constexpr uint32_t more_for(const Store& s, uint32_t files) noexcept { return static_cast<uint32_t>(std::min<uint64_t>(s.most, uint64_t{files} + s.spare)); }
constexpr uint32_t grown(uint32_t usual, uint32_t by) noexcept { return usual > kMostPlaces - by ? usual : usual + by; }
template <size_t K> uint32_t on_ask(void* table, uint32_t count, uint32_t name, uint32_t usual) noexcept
{
    const uint32_t n = g_ask(table, count, name, usual);
    g_usual[K].store(n, std::memory_order_relaxed);
    return grown(n, g_more[K]);
}
constexpr Ask kOnAsk[kStoreCount] = {&on_ask<0>, &on_ask<1>, &on_ask<2>, &on_ask<3>};

// A call of the game that has not run yet is led to a function of ours. (redirect() changes a call the game may be in the middle of, in one go, and for that the call has to lie in
// one piece of eight bytes; these do not.)
bool lead(uint64_t call, uint64_t expected, void* ours) noexcept
{
    __try {
        auto* const at = reinterpret_cast<uint8_t*>(static_cast<uintptr_t>(call));
        int32_t way = 0;
        std::memcpy(&way, at + 1, sizeof way);
        if (at[0] != 0xE8 || call + 5 + static_cast<int64_t>(way) != expected)
            return false;
        void* const jump = jump_near(call, ours);
        const int64_t reach = static_cast<int64_t>(reinterpret_cast<uintptr_t>(jump)) - static_cast<int64_t>(call + 5);
        way = static_cast<int32_t>(reach);
        if (!jump || way != reach)
            return false;
        DWORD before = 0, unused = 0;
        if (!VirtualProtect(at, 5, PAGE_EXECUTE_READWRITE, &before))
            return false;
        std::memcpy(at + 1, &way, sizeof way);
        VirtualProtect(at, 5, before, &unused);
        FlushInstructionCache(GetCurrentProcess(), at, 5);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
template <class T> T peek(uint64_t at, T otherwise) noexcept
{
    __try {
        return *reinterpret_cast<const T*>(static_cast<uintptr_t>(at));
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return otherwise;
    }
}
// Counts the files of a folder by the kinds the stores are for, and all of them (no sub-folders).
void count_kinds(const wchar_t* folder, uint32_t files[kStoreCount], uint32_t* all = nullptr) noexcept
{
    wchar_t every[1040];
    const size_t n = std::wcslen(folder);
    if (n == 0 || n > 1030 || wcscpy_s(every, folder) != 0 || wcscat_s(every, folder[n - 1] == L'\\' || folder[n - 1] == L'/' ? L"*" : L"\\*") != 0)
        return;
    WIN32_FIND_DATAW d;
    const HANDLE h = FindFirstFileExW(every, FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
    if (h == INVALID_HANDLE_VALUE)
        return;
    do {
        if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
            continue;
        if (all)
            ++*all;
        const wchar_t* const dot = std::wcsrchr(d.cFileName, L'.');
        for (size_t k = 0; dot && k < kStoreCount; ++k)
            if (_wcsicmp(dot, kStores[k].kind) == 0)
                ++files[k];
    } while (FindNextFileW(h, &d));
    FindClose(h);
}
// While the plugin is loaded: the stores are not made yet, their asks are led here. `files`: how many files of each store's kind the map's folders hold. -> how many stores
uint32_t room(const Plugin* p, const uint32_t files[kStoreCount]) noexcept
{
    g_ask = reinterpret_cast<Ask>(static_cast<uintptr_t>(p->base + kAsk));
    uint32_t done = 0;
    for (size_t k = 0; k < kStoreCount; ++k) {
        const Store& s = kStores[k];
        g_more[k] = more_for(s, files[k]);
        if (peek<uint8_t>(p->base + s.store + kStoreMade, 1) != 0) {
            log(p, VISE_LOG_WARN, "more places for %s files: NOT IN PLACE, the game has made that store already", s.files);
            continue;
        }
        g_led[k] = lead(p->base + s.call, p->base + kAsk, reinterpret_cast<void*>(kOnAsk[k]));
        if (!g_led[k])
            log(p, VISE_LOG_WARN, "more places for %s files: NOT IN PLACE, the call is not the one it knows", s.files);
        done += g_led[k];
    }
    return done;
}
bool store_full(const void* store) noexcept // only for a store of the make above
{
    __try {
        const auto* const s = static_cast<const uint8_t*>(store);
        uint32_t places = 0, room_of = 0, first = 0;
        std::memcpy(&places, s + kStorePlaces, 4), std::memcpy(&room_of, s + kStoreRoom, 4), std::memcpy(&first, s + kStoreFree, 4);
        return places != 0 && places == room_of && first == kNoneFree;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

// ---- 2. sets of loose files ----
constexpr uint64_t kOwnReader = 0x07BC7FC0;  // where the game keeps its own reader of loose files
constexpr uint64_t kSecondTable = 0x0631D1E0; // the reader's second table of functions: by this one the register knows it
constexpr uint64_t kNoName = 0x0678D1BB;      // the name of a reader's first, empty place
constexpr uint64_t kSignIn = 0x0258E220, kStoreOf = 0x055AEC90, kFileNumber = 0x04D9EDB0, kLoaded = 0x04E51F40, kSetPlace = 0x05561790, kSetPacked = 0x055AEC40;
constexpr size_t kTableBytes = 0x410;         // the reader's table of functions; one pointer lies in front of it
constexpr uint64_t kSlotPlace = 0x2A8, kSlotPacked = 0x308, kSlotWhichSet = 0x3D0, kStoreSlotFind = 0x10, kStoreSlotLong = 0xC8;
// a reader: +0 table, +8 second table, +0x10 itself, +0x18 / +0x1C room for open files, +0x20 the list of them, +0x25A8 64 blocks of 1,024 files of 0x30 bytes, +0x27A8 how many
constexpr size_t kReaderBytes = 0x27C0, kBlockBytes = 0xC000, kFirstBlock = 0x25A8, kFiles = 0x27A8;
constexpr uint32_t kMostSets = 9, kASet = 65000; // a set could take 65,535: the last block stays a little empty
// How many loose files a map may bring in all, "stream" and the second folder together: the number VISE's own setting for its folder ends at. The game itself gives up near 1.4
// million: its memory is used up then, it stops itself at +0x22106E0 and hangs (tried with small files; a map of big ones may get there sooner).
constexpr uint32_t kMostFiles = 524288;
constexpr size_t most_of_second(uint32_t in_first) noexcept { return in_first < kMostFiles ? kMostFiles - in_first : 0; }
constexpr uint32_t kOpen = 4096;
// the register of sets: {u16 most, u16 used, +0x10 -> sets 0..999, +0x20 -> the sets from 1000 on}
constexpr uint32_t kLowSets = 1000;

using Open = OpenFile; // one place in a reader's list of open files (Windows has a function of the same name)
struct Set {
    uint8_t* reader = nullptr;
    uint32_t number = 0, files = 0;
};
Set g_sets[kMostSets];
std::atomic<uint32_t> g_set_count{0};
uint32_t g_numbers[kMostSets]{};
template <size_t K> uint32_t which_set(void*) noexcept { return g_numbers[K]; }
using WhichSet = uint32_t (*)(void*);
constexpr WhichSet kWhichSet[kMostSets] = {&which_set<0>, &which_set<1>, &which_set<2>, &which_set<3>, &which_set<4>, &which_set<5>, &which_set<6>, &which_set<7>, &which_set<8>};

bool is_reader(const void* reader) noexcept
{
    for (uint32_t i = 0, n = g_set_count.load(std::memory_order_acquire); i < n; ++i)
        if (g_sets[i].reader == reader)
            return true;
    return false;
}
bool is_set(uint32_t number) noexcept
{
    for (uint32_t i = 0, n = g_set_count.load(std::memory_order_acquire); i < n; ++i)
        if (g_sets[i].number == number)
            return true;
    return false;
}

// The place of a set in the register, or nullptr.
uint64_t* place_of(void* sets, uint32_t number) noexcept
{
    auto* const r = static_cast<uint8_t*>(sets);
    uint16_t most = 0;
    std::memcpy(&most, r, 2);
    if (number >= most)
        return nullptr;
    uint64_t* list = nullptr;
    std::memcpy(&list, r + (number < kLowSets ? 0x10 : 0x20), sizeof list);
    return list ? list + (number < kLowSets ? number : number - kLowSets) : nullptr;
}
// The highest number nobody has: the game gives its packs the lowest free one. 0: none.
uint32_t free_number(void* sets) noexcept
{
    uint16_t most = 0;
    std::memcpy(&most, sets, 2);
    for (uint32_t i = most; i-- > 1;)
        if (const uint64_t* const at = place_of(sets, i); at && *at == 0)
            return i;
    return 0;
}
// One piece of memory holds a reader and what belongs to it: the reader, its table of functions (with the pointer in front of it), its first block of files and its list of open
// files. The block begins at a multiple of 64 bytes, as the game's own memory does: the game fills a file's entry 16 and 32 bytes at a time.
constexpr size_t kTableAt = kReaderBytes, kBlockAt = (kTableAt + 8 + kTableBytes + 63) / 64 * 64, kOpenAt = kBlockAt + kBlockBytes, kSetBytes = kOpenAt + kOpen * sizeof(OpenFile);
static_assert(kBlockAt % 64 == 0 && kOpenAt % 8 == 0 && kTableAt % 8 == 0);
// Fills a reader as the game fills its own when it makes it. `memory`: kSetBytes, all zero, beginning at a multiple of 64 bytes.
void fill_reader(uint8_t* memory, const uint64_t* games_table, uint64_t second_table, uint64_t no_name, WhichSet which) noexcept
{
    uint8_t* const r = memory;
    auto* const table = reinterpret_cast<uint64_t*>(memory + kTableAt);
    uint8_t* const first = memory + kBlockAt;
    auto* const open = reinterpret_cast<OpenFile*>(memory + kOpenAt);
    std::memcpy(table, games_table - 1, 8 + kTableBytes);
    table[1 + kSlotWhichSet / 8] = reinterpret_cast<uint64_t>(which);
    for (uint32_t i = 0; i < kOpen; ++i)
        open[i] = {-1, 0, 0, nullptr};
    for (size_t at = 0x28; at < kFirstBlock; at += sizeof(OpenFile)) // its built-in list of 400, unused
        std::memcpy(r + at, &open[0], sizeof(OpenFile));
    const uint64_t one = reinterpret_cast<uintptr_t>(table + 1), self = reinterpret_cast<uintptr_t>(r), list = reinterpret_cast<uintptr_t>(open), block = reinterpret_cast<uintptr_t>(first);
    const uint32_t room_for = kOpen, files = 1; // place 0 is the reader's own empty one
    std::memcpy(r, &one, 8), std::memcpy(r + 8, &second_table, 8), std::memcpy(r + 0x10, &self, 8), std::memcpy(r + 0x18, &room_for, 4), std::memcpy(r + 0x1C, &room_for, 4), std::memcpy(r + 0x20, &list, 8);
    std::memcpy(r + kFirstBlock, &block, 8), std::memcpy(r + kFiles, &files, 4);
    std::memcpy(first + 0x20, &no_name, 8);
    first[0x28] = 0xFF;
}

bool make_set(const Plugin* p, uint32_t k) noexcept
{
    __try {
        void* const sets = *reinterpret_cast<void**>(static_cast<uintptr_t>(p->base + kReaders));
        const uint32_t number = sets ? free_number(sets) : 0;
        auto* const memory = number ? static_cast<uint8_t*>(VirtualAlloc(nullptr, kSetBytes, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE)) : nullptr;
        if (!memory)
            return false;
        fill_reader(memory, reinterpret_cast<const uint64_t*>(static_cast<uintptr_t>(p->base + kLooseTable)), p->base + kSecondTable, p->base + kNoName, kWhichSet[k]);
        g_numbers[k] = number;
        g_sets[k] = {memory, number, 0};
        // the register knows a reader by its second table, as the game's own readers enter themselves
        if (InterlockedCompareExchange64(reinterpret_cast<volatile LONG64*>(place_of(sets, number)), static_cast<LONG64>(reinterpret_cast<uintptr_t>(memory + 8)), 0) != 0)
            return false;
        InterlockedIncrement16(reinterpret_cast<volatile SHORT*>(static_cast<uint8_t*>(sets) + 2));
        g_set_count.store(k + 1, std::memory_order_release);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

enum class Signed : uint32_t { fresh, exchanged, late, wait, no_place, no_kind, refused, fault, full, count };
constexpr const char* kSignedWords[] = {"new", "in place of the game's own", "too late, the game's own is loaded", "", "no place in the set", "of no kind the game knows", "refused by the game", "a fault", "no place in the store"};
struct Key { uint32_t kind, unused; uint64_t name; };
template <class F> F slot_of(void* thing, uint64_t slot) noexcept { return reinterpret_cast<F>((*static_cast<uint64_t**>(thing))[slot / 8]); }
// Signs one file in. `number` is 0 for a file that has no place in the set yet, and keeps the place for a second try.
Signed sign_in(const Plugin* p, Set& set, const char* path, uint32_t& number) noexcept
{
    __try {
        void* const r = set.reader;
        const uint64_t game = p->base;
        if (!number) {
            const uint16_t place = slot_of<uint16_t (*)(void*, const char*)>(r, kSlotPlace)(r, path);
            if (place == 0xFFFF)
                return Signed::no_place;
            number = set.number << 16 | place;
            ++set.files;
        }
        const uint32_t kind = slot_of<Kind>(r, kSlotKind)(r, number);
        if (kind >= kNoKind)
            return Signed::no_kind;
        void* const store = reinterpret_cast<void* (*)(uint32_t)>(static_cast<uintptr_t>(game + kStoreOf))(kind);
        if (!store)
            return Signed::wait;
        const uint32_t brief = slot_of<Kind>(r, kSlotShort)(r, number);
        const uint64_t name = slot_of<Number>(r, kSlotNumber)(r, number);
        const uint8_t packed = slot_of<uint8_t (*)(void*, uint32_t)>(r, kSlotPacked)(r, number);
        const bool by_long = slot_of<uint8_t (*)(void*)>(store, kStoreSlotLong)(store) != 0;
        const Key key{by_long ? 4u : 3u, 0, by_long ? name : brief};
        uint32_t local = kNoFile;
        slot_of<void (*)(void*, uint32_t*, const Key*)>(store, kStoreSlotFind)(store, &local, &key);
        if ((local & kNoFile) == kNoFile) { // the game has no file of this name: a new one
            if (store_full(store))
                return Signed::full;
            uint32_t file = 0x0FFFFFFF;
            reinterpret_cast<uint32_t* (*)(uint32_t*, uint32_t)>(static_cast<uintptr_t>(game + kSignIn))(&file, number);
            return (file & 0x0FFFFFFF) == 0x0FFFFFFF ? Signed::refused : Signed::fresh;
        }
        uint32_t first = 0, file = 0x0FFFFFFF;
        std::memcpy(&first, static_cast<const uint8_t*>(store) + 8, 4);
        reinterpret_cast<uint32_t* (*)(uint32_t, uint32_t*, uint32_t)>(static_cast<uintptr_t>(game + kFileNumber))(first, &file, local);
        if (reinterpret_cast<uint8_t (*)(uint32_t)>(static_cast<uintptr_t>(game + kLoaded))(file))
            return Signed::late;
        uint32_t copy = file;
        reinterpret_cast<void (*)(uint32_t*, uint32_t)>(static_cast<uintptr_t>(game + kSetPlace))(&copy, number);
        reinterpret_cast<void (*)(uint32_t, uint8_t)>(static_cast<uintptr_t>(game + kSetPacked))(file, packed);
        return Signed::exchanged;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return Signed::fault;
    }
}

// The folder: its files are listed and looked over by helpers, never much further than the game has got (Windows forgets a look after half a minute). The helpers never end (ahead.hpp
// says why): when all is done they wait for something that never comes.
constexpr uint32_t kHelpers = 16, kAhead = 8000; // a look takes a helper 3 ms: 16 of them are well ahead of the game
constexpr const wchar_t* kKinds[] = {L".zdd", L".ztd", L".zbn", L".zdr"};
struct Folder {
    std::wstring path;                 // ends with a backslash
    std::vector<std::wstring> names;   // written by the first helper before `listed`, never changed afterwards
    std::atomic<bool> listed{false}, listing{false};
    std::atomic<size_t> looked{0}, signed_in{0};
    std::atomic<uint32_t> not_opened{0}, left_out{0};
    HANDLE never = nullptr;
    uint32_t helpers = 0;
};
Folder g_folder;
bool wanted_kind(const wchar_t* name) noexcept
{
    const wchar_t* const dot = std::wcsrchr(name, L'.');
    for (const wchar_t* const k : kKinds)
        if (dot && _wcsicmp(dot, k) == 0)
            return true;
    return false;
}
DWORD WINAPI helper(void* user) noexcept
{
    Folder& f = *static_cast<Folder*>(user);
    if (!f.listing.exchange(true)) {
        WIN32_FIND_DATAW d;
        const HANDLE h = FindFirstFileExW((f.path + L"*").c_str(), FindExInfoBasic, &d, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
        if (h != INVALID_HANDLE_VALUE) {
            do {
                if (d.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY)
                    continue;
                if (wanted_kind(d.cFileName))
                    f.names.emplace_back(d.cFileName);
                else
                    f.left_out.fetch_add(1, std::memory_order_relaxed);
            } while (FindNextFileW(h, &d));
            FindClose(h);
        }
        f.listed.store(true, std::memory_order_release);
    }
    while (!f.listed.load(std::memory_order_acquire))
        Sleep(5);
    for (;;) {
        size_t i = f.looked.load(std::memory_order_relaxed);
        if (i >= f.names.size())
            break;
        if (i >= f.signed_in.load(std::memory_order_relaxed) + kAhead) {
            Sleep(2);
            continue;
        }
        if (!f.looked.compare_exchange_weak(i, i + 1, std::memory_order_relaxed))
            continue;
        const HANDLE h = CreateFileW((f.path + f.names[i]).c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr, OPEN_EXISTING, 0, nullptr);
        if (h == INVALID_HANDLE_VALUE) {
            f.not_opened.fetch_add(1, std::memory_order_relaxed);
            continue;
        }
        char start[16];
        DWORD got = 0;
        (void)ReadFile(h, start, sizeof start, &got, nullptr);
        CloseHandle(h);
    }
    WaitForSingleObject(f.never, INFINITE);
    return 0;
}

struct Hand {
    bool on = false, began = false, done = false, covered = false, shown_once = false;
    size_t most = kMostFiles; // so many files of the second folder are signed in: what "stream" leaves of kMostFiles
    uint64_t loading = 0, faded_in = 0; // two of the game's script functions, by their numbers
    size_t next = 0;
    uint32_t number = 0; // of the file a second try is owed
    uint32_t counts[static_cast<size_t>(Signed::count)]{};
    uint64_t began_at = 0, told_at = 0, waiting_since = 0;
    vise_handle_t cover{};
};
Hand g_hand;
constexpr uint32_t kFastMs = 250, kThinMs = 4, kWaitMs = 120000;

void VISE_CALL on_covered(void*, vise_str_view_t, vise_str_view_t payload) noexcept
{
    // {"on":true}: the map's script has put its black picture up; {"on":false}: it is gone, the player sees the world
    if (payload.data)
        g_hand.covered = std::string_view(payload.data, payload.len).find("true") != std::string_view::npos;
}
// Does the player see the world just now? While they do not, signing in may take most of every tick.
bool world_shown(const Plugin* p, const Hand& h) noexcept
{
    if (h.covered)
        return false;
    if (!h.loading || !h.faded_in)
        return true; // nobody to ask
    vise_native_ctx_v1 a{}, b{};
    a.size = b.size = sizeof a;
    if (p->host->invoke_native(p->host->ctx, h.loading, &a) != VISE_OK || p->host->invoke_native(p->host->ctx, h.faded_in, &b) != VISE_OK)
        return true;
    return (a.returns[0] & 0xFF) == 0 && (b.returns[0] & 0xFF) != 0;
}
void tell(const Plugin* p, size_t left, size_t all) noexcept
{
    char t[96];
    const int n = std::snprintf(t, sizeof t, "{\"left\":%zu,\"all\":%zu}", left, all);
    if (n > 0 && p->host->size >= offsetof(vise_host_api_v1, emit_event) + sizeof(p->host->emit_event) && p->host->emit_event)
        (void)p->host->emit_event(p->host->ctx, view("atlasvi:more"), {t, static_cast<size_t>(n)}, VISE_EVENT_EMIT_DEFERRED | VISE_EVENT_EMIT_EXCLUDE_SELF);
}
// While the plugin is loaded: `folder` is the map's second folder (with or without a backslash at its end). False: there is none, or nothing could be started.
bool begin(const Plugin* p, const wchar_t* folder) noexcept
{
    const DWORD is = GetFileAttributesW(folder);
    if (is == INVALID_FILE_ATTRIBUTES || !(is & FILE_ATTRIBUTE_DIRECTORY))
        return false;
    g_folder.path = folder;
    if (g_folder.path.back() != L'\\' && g_folder.path.back() != L'/')
        g_folder.path += L'\\';
    g_folder.never = CreateEventW(nullptr, TRUE, FALSE, nullptr);
    while (g_folder.never && g_folder.helpers < kHelpers) {
        const HANDLE t = CreateThread(nullptr, 0, &helper, &g_folder, 0, nullptr);
        if (!t)
            break;
        SetThreadPriority(t, THREAD_PRIORITY_BELOW_NORMAL);
        CloseHandle(t);
        ++g_folder.helpers;
    }
    if (g_folder.helpers == 0)
        return false;
    if (p->host->size >= offsetof(vise_host_api_v1, subscribe_event) + sizeof(p->host->subscribe_event) && p->host->subscribe_event)
        (void)p->host->subscribe_event(p->host->ctx, view("atlasvi:covered"), &on_covered, nullptr, &g_hand.cover);
    if (p->host->size >= offsetof(vise_host_api_v1, resolve_native_name) + sizeof(p->host->resolve_native_name) && p->host->resolve_native_name && p->host->invoke_native &&
        (p->host->resolve_native_name(p->host->ctx, view("DLC::GET_IS_LOADING_SCREEN_ACTIVE"), &g_hand.loading) != VISE_OK ||
         p->host->resolve_native_name(p->host->ctx, view("CAMERA::IS_SCREEN_FADED_IN"), &g_hand.faded_in) != VISE_OK))
        g_hand.loading = g_hand.faded_in = 0;
    g_hand.on = true;
    return true;
}
void show_stores(const Plugin* p) noexcept
{
    for (size_t k = 0; k < kStoreCount; ++k)
        if (g_led[k]) {
            const uint64_t s = p->base + kStores[k].store;
            log(p, VISE_LOG_INFO, "the store for %s files has %u places, %u taken (the game alone would have %u)", kStores[k].files, peek<uint32_t>(s + kStorePlaces, 0), peek<uint32_t>(s + kStoreUsed, 0), g_usual[k].load(std::memory_order_relaxed));
        }
}
void tick(Plugin* p) noexcept
{
    Hand& h = g_hand;
    if (!h.on || h.done)
        return;
    Folder& f = g_folder;
    if (!f.listed.load(std::memory_order_acquire) || !peek<void*>(p->base + kOwnReader, nullptr) || !peek<void*>(p->base + kReaders, nullptr))
        return; // the folder is not listed yet, or the game's own reader is not there yet
    const size_t all = std::min(f.names.size(), h.most);
    const uint64_t now = GetTickCount64();
    if (!h.began) {
        h.began = true;
        h.began_at = h.told_at = now;
        log(p, VISE_LOG_INFO, MORE_FILES_FOLDER ": %zu files to sign in (%u of other kinds are left out: they belong into \"stream\")", all, f.left_out.load(std::memory_order_relaxed));
        if (all < f.names.size())
            log(p, VISE_LOG_WARN, MORE_FILES_FOLDER ": %zu FILES TOO MANY, they are left out: a map may bring %u loose files in all, with those in \"stream\"", f.names.size() - all, kMostFiles);
        show_stores(p);
        if (all)
            tell(p, all, all);
    }
    const bool shown = world_shown(p, h);
    h.shown_once = h.shown_once || shown;
    const uint32_t for_ms = shown ? kThinMs : kFastMs;
    char path[1040];
    while (h.next < all && GetTickCount64() - now < for_ms) {
        if (h.next >= f.looked.load(std::memory_order_relaxed))
            break; // the helpers first
        const uint32_t k = static_cast<uint32_t>(h.next / kASet);
        if (k >= kMostSets || (k >= g_set_count.load(std::memory_order_relaxed) && !make_set(p, k))) {
            log(p, VISE_LOG_WARN, MORE_FILES_FOLDER ": NO SET FOR THE FILES FROM %zu ON (%u sets are there, %u is the most)", h.next, g_set_count.load(std::memory_order_relaxed), kMostSets);
            h.counts[static_cast<size_t>(Signed::no_place)] += static_cast<uint32_t>(all - h.next);
            h.next = all;
            break;
        }
        if (g_sets[k].files == 0 && h.number == 0)
            log(p, VISE_LOG_INFO, MORE_FILES_FOLDER ": set %u is number %u in the game", k + 1, g_sets[k].number);
        const int n = WideCharToMultiByte(CP_UTF8, 0, (f.path + f.names[h.next]).c_str(), -1, path, sizeof path, nullptr, nullptr);
        Signed how = n > 0 ? sign_in(p, g_sets[k], path, h.number) : Signed::no_place;
        if (how == Signed::wait) { // the store of this kind is not made yet: once more at the next tick, for two minutes
            if (!h.waiting_since)
                h.waiting_since = now;
            if (now - h.waiting_since < kWaitMs)
                break;
            how = Signed::refused;
        }
        h.waiting_since = 0;
        h.number = 0;
        const uint32_t so_many = ++h.counts[static_cast<size_t>(how)];
        if (how > Signed::wait && so_many <= 3)
            log(p, VISE_LOG_WARN, MORE_FILES_FOLDER ": %ls is not in the game: %s", f.names[h.next].c_str(), kSignedWords[static_cast<size_t>(how)]);
        f.signed_in.store(++h.next, std::memory_order_relaxed);
        if (how == Signed::fault) { // something in the game gave way: whatever it was, nothing more is asked of it
            log(p, VISE_LOG_WARN, MORE_FILES_FOLDER ": STOPPED after that fault, %zu files are not signed in", all - h.next);
            h.counts[static_cast<size_t>(Signed::no_place)] += static_cast<uint32_t>(all - h.next);
            h.next = all;
            break;
        }
    }
    if (h.next < all) {
        if (now - h.told_at >= 500) {
            h.told_at = now;
            tell(p, all - h.next, all);
        }
        return;
    }
    h.done = true;
    tell(p, 0, all);
    const auto c = [&h](Signed s) { return h.counts[static_cast<size_t>(s)]; };
    const uint32_t lost = c(Signed::late) + c(Signed::no_place) + c(Signed::no_kind) + c(Signed::refused) + c(Signed::fault) + c(Signed::full);
    log(p, lost ? VISE_LOG_WARN : VISE_LOG_INFO, MORE_FILES_FOLDER ": %zu files signed in through %u sets in %.1f s: %u new, %u in place of the game's own%s; NOT in the game: %u too late (the game's own was loaded), %u without a place in a store, %u others; %u could not be opened ahead",
        all, g_set_count.load(std::memory_order_relaxed), static_cast<double>(GetTickCount64() - h.began_at) / 1000.0, c(Signed::fresh), c(Signed::exchanged), h.shown_once ? " (some of them with the world already shown)" : "",
        c(Signed::late), c(Signed::full), c(Signed::no_place) + c(Signed::no_kind) + c(Signed::refused) + c(Signed::fault), f.not_opened.load(std::memory_order_relaxed));
    show_stores(p);
}
}
