// kinds.inl: the running game takes in single new files: a model picked in the catalog, and the list of kinds that names it. No restart, and nothing else is looked at again.
// The way of VISE's own file loader (GPL-3.0, plugins/vise-vfs/src/stream_hook.cpp): the game's reader of loose files gives the file a number. What the game does not have yet goes into its book as something new, what it has gets this file in place
// of its own, but only while nobody uses it. The book of the kinds keeps a new list from then on.
namespace kinds {
constexpr uint64_t kReader = 0x07BC7FC0, kReaderTable = 0x0631CDD0, kTakeIn = 0x0258E220, kModule = 0x055AEC90, kBook = 0x07C21AC8, kManager = 0x0764B240, kRow = 0x04DA24A0, kKeep = 0x01A24810, kNumber = 0x04D9EDB0, kInUse = 0x04E51F40, kPutFile = 0x05561790, kPutSort = 0x055AEC40; constexpr uint32_t kBookKind = 0x4A, kNowhere = 0x3FFFFF, kNoFile = 0x0FFFFFFF;
struct Found { uint64_t table = 0; uint32_t room = 0, row = 0; uint8_t in_ = 0xFF; }; struct Asked { uint32_t kind, none; uint64_t number; };
template <class F> F way(void* o, size_t at) { return reinterpret_cast<F>((*reinterpret_cast<uint64_t**>(o))[at / 8]); }
int keep_list(uint32_t f) // the book of the kinds keeps this list
{
    uint8_t* const book = static_cast<uint8_t*>(reinterpret_cast<void* (*)(uint32_t)>(g_base + kModule)(kBookKind)); if (book != reinterpret_cast<uint8_t*>(g_base + kBook)) return 6; const uint32_t first = get<uint32_t>(book, 8), pool = get<uint32_t>(book, 12); if (f < first || f - first >= kNowhere) return 7;
    const uint32_t in_book = (pool & 0x3F) << 22 | (f - first); uint8_t* const row = reinterpret_cast<uint8_t* (*)(void*, uint32_t)>(g_base + kRow)(book, in_book); if (!row) return 8; row[12] |= 1; Found o; const uint16_t how = 2; reinterpret_cast<void (*)(Found*, const uint32_t*, const uint32_t*, const uint16_t*)>(g_base + kKeep)(&o, &in_book, &f, &how); return o.in_ <= 1 ? 0 : 9;
}
int take_in_(const char* path, uint32_t* file, bool* had) // 0: done; 20: the game uses its own one just now; else the step that did not work
{
    __try {
        void* const reader = *reinterpret_cast<void**>(g_base + kReader); if (!reader || *reinterpret_cast<uint64_t*>(reader) != g_base + kReaderTable) return 1; if (!*reinterpret_cast<uint64_t*>(g_base + kManager)) return 2; const uint32_t n = way<uint16_t (*)(void*, const char*)>(reader, 0x2A8)(reader, path); if (n == 0xFFFF) return 3;
        const uint32_t sort = way<uint32_t (*)(void*, uint32_t)>(reader, 0x2C0)(reader, n); if (sort >= 0xFF) return 4; uint8_t* const book = static_cast<uint8_t*>(reinterpret_cast<void* (*)(uint32_t)>(g_base + kModule)(sort)); if (!book) return 5; const bool long_ = way<uint8_t (*)(void*)>(book, 0xC8)(book) != 0;
        const Asked q{long_ ? 4u : 3u, 0, long_ ? way<uint64_t (*)(void*, uint32_t)>(reader, 0x2B8)(reader, n) : way<uint32_t (*)(void*, uint32_t)>(reader, 0x2B0)(reader, n)}; if (!q.number) return 10; if (const char* const h = std::strstr(path, "hash_"); h && long_ && std::strtoull(h + 5, nullptr, 16) != q.number) return 14; /* the reader understands the name as we do */ uint32_t place = kNowhere, f = kNoFile; way<void (*)(void*, uint32_t*, const Asked*)>(book, 0x10)(book, &place, &q); *had = place != kNowhere;
        if (*had) { reinterpret_cast<uint32_t* (*)(uint32_t, uint32_t*, uint32_t)>(g_base + kNumber)(get<uint32_t>(book, 8), &f, place); if (f >= kNoFile) return 11; if (reinterpret_cast<uint8_t (*)(uint32_t)>(g_base + kInUse)(f)) { *file = f; return 20; } uint32_t c = f; reinterpret_cast<void (*)(uint32_t*, uint32_t)>(g_base + kPutFile)(&c, n); reinterpret_cast<void (*)(uint32_t, uint8_t)>(g_base + kPutSort)(f, way<uint8_t (*)(void*, uint32_t)>(reader, 0x308)(reader, n) ? 1 : 0); }
        else { reinterpret_cast<uint32_t* (*)(uint32_t*, uint32_t)>(g_base + kTakeIn)(&f, n); if (f >= kNoFile) return 12; } *file = f; return sort == kBookKind ? keep_list(f) : 0;
    } __except (EXCEPTION_EXECUTE_HANDLER) { return 13; }
}
int take_in(const std::string& path, bool quiet = false) { uint32_t f = 0; bool had = false; const int bad = take_in_(path.c_str(), &f, &had); const std::string n = path.substr(path.find_last_of("/\\") + 1); if (bad && bad != 20) log("[Sculptor] the game did not take %s (step %d)", n.c_str(), bad); else if (!quiet) log("[Sculptor] %s %s: file %u", n.c_str(), bad ? "is in use, the game keeps its own for now" : had ? "is in place of the game's own" : "is new in the game", f); return bad; }
}
