// live_swap.hpp: a few files of the running map are exchanged for newer ones of the same names, for AtlasVI's Build button.
// The stage is not cleared, only what stands on the changed files leaves it: the placement lists that hold a changed piece or need a changed type list, and the changed solids, are taken off the stage
// (their reach goes below nothing), the changed files are thrown out of memory, the new ones are put behind the same numbers, and the lists come back and bring the new pieces along. The rest of the map
// stays where it is.
// AtlasVI's builder writes what is to be done, one thing a line:
//   N <kind, hex> <number, 16 digits> <short number, 8 digits> <file name>    a file in the folder
//   S <number, 16 digits> <short number, 8 digits>                            a list that holds one of the changed pieces
//   P <number> <12 numbers> / Q <number> <6 numbers>                          new boxes of a list / of a solid, as in the map's list (the file itself has an N line)
//   L <file name>                                                             the list of the waves on the beaches (wave_list.hpp), a file in the folder
// Pictures (kind 05: the sea's depth, colour, waves) are held by the game from its start or by the squares round the viewer. They do not leave: the new dots are painted over the loaded ones, the same
// size for each name. A picture with a name the game does not know yet (a square of sea that got a beach) is signed in, then the lists of the squares are made anew.
// The squares round the viewer are copied into one big picture for each kind, and a square with the same number is never copied twice: old breakers would roll on round nothing. So at the end the game is
// made to bring the changed ones to memory and to copy them again (copied_squares.hpp).
#pragma once
#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <string_view>
#include <vector>
namespace atlasvi {
enum class Copies { bring, there, again, over };                                    // the squares' copies: bring the squares to memory; are the changed ones there? copy them again; as it was before
struct SwapGame {                                                                   // what this needs from the game; slot = the place in a kind's own table
    static constexpr uint32_t kNone = UINT32_MAX;
    uint32_t (*slot)(uint32_t kind, uint64_t number, uint32_t brief);               // kNone: the game does not know such a file
    uint32_t (*announce)(const char* path);                                         // the game's own number for a loose file; kNone: refused
    bool (*in_memory)(uint32_t kind, uint32_t slot);
    bool (*on_stage)(uint32_t kind, uint32_t slot);                                 // lists and solids: wanted just now
    float (*reach)(uint32_t kind, uint32_t slot, const float* set);                 // how near the viewer must be (squared); below nothing: never
    void (*drop)(uint32_t kind, uint32_t slot);                                     // out of memory, if nothing holds it: asked for now, gone a moment later in the same frame or in the next one
    bool (*put)(uint32_t kind, uint32_t slot, uint32_t raw);                        // the file behind this place is that one from now on
    void (*box)(uint32_t kind, uint32_t slot, const float* middle, const uint32_t* size); // three numbers each (a solid has one size)
    int (*users)(uint32_t kind, uint32_t slot, uint32_t* out, int room);            // the lists in memory (or wanted) that need this one: a type list, or a list that is their parent
    uint32_t (*room)();                                                             // how many more loose files the game can take in this run
    uint32_t (*sign)(uint32_t kind, uint32_t raw);                                  // makes a file of a new name known: its slot, or kNone
    bool (*paint)(uint32_t kind, uint32_t slot, const char* path);                  // the dots of that file over the loaded picture
    bool (*beach)(const char* path);                                                // the list of the waves on the beaches
    void (*squares)();                                                              // the lists of the sea's squares, after new names
    bool (*time)();                                                                 // may more be done in this frame?
    bool (*copies)(Copies what, const uint32_t* slots, size_t count);               // the big pictures the sea's squares are copied into (there: true when all are; again: true if one was among them)
};
class LiveSwap {
public:
    static constexpr uint32_t kList = 0x49, kTypes = 0x4A, kSolid = 0x06, kPicture = 0x05;
    static constexpr int kRest = 1, kHurry = 90, kStill = 45, kOpenAtOnce = 8, kLeave = 600, kGo = 300, kStuck = 10, kCome = 900, kBring = 120, kCopy = 9; // files opened in a frame at least; frames until lists must be gone, files be gone (none has gone for ten frames: the rest is held by something, like the pieces of the game's own map picture), lists be back
    struct News { uint32_t files = 0, left = 0, lists = 0, stayed = 0, painted = 0, fresh = 0; const char* error = ""; std::string held; }; // stayed: lists that did not leave; held: the names of a few files that something still holds
    enum class At { rest, opening, leaving, going, painting, coming, done };
    At at() const { return at_; }
    const News& news() const { return news_; }
    size_t files() const { return files_.size(); }
    bool busy() const { return at_ != At::rest && at_ != At::done; }
    void fail(const char* why) { news_ = {}; news_.error = why; at_ = At::done; }
    void give_back(const SwapGame& g) { for (const Off& o : off_) (void)g.reach(o.kind, o.slot, &o.reach); off_.clear(); if (copied_ >= 0 && at_ == At::coming) (void)g.copies(Copies::over, squares_.data(), squares_.size()); copied_ = -1; }
    size_t off() const { return off_.size(); }

    // Reads what is to be done. False: not understood or busy (nothing has been touched then).
    bool begin(std::string_view folder, std::string_view lines)
    {
        if (busy()) return false;
        files_.clear(), stands_.clear(), boxes_.clear(), off_.clear(), beach_.clear(); news_ = {}; next_ = 0; turn_ = 0;
        std::string path(folder); while (!path.empty() && (path.back() == '\\' || path.back() == '/')) path.pop_back();
        for (size_t i = 0; i < lines.size();) {
            size_t end = lines.find('\n', i); if (end == lines.npos) end = lines.size();
            std::string_view l = lines.substr(i, end - i); i = end + 1; while (!l.empty() && (l.back() == '\r' || l.back() == ' ')) l.remove_suffix(1);
            if (l.empty() || l[0] == '#') continue;
            const std::string_view what = word(l); uint64_t n = 0, kind = 0, brief = 0;
            if (what == "N") {
                File f; if (!hex(word(l), kind) || kind > 0xFF || !hex(word(l), n) || !hex(word(l), brief) || brief > UINT32_MAX || l.empty() || l.find_first_of("\\/:") != l.npos) return stop("a line was not understood");
                f.kind = static_cast<uint32_t>(kind); f.number = n; f.brief = static_cast<uint32_t>(brief); f.path = path + '\\' + std::string(l); files_.push_back(std::move(f));
            } else if (what == "S") {
                if (!hex(word(l), n) || !hex(word(l), brief) || brief > UINT32_MAX || !l.empty()) return stop("a line was not understood");
                stands_.push_back({n, static_cast<uint32_t>(brief)});
            } else if (what == "L") {
                if (l.empty() || l.find_first_of("\\/:") != l.npos) return stop("a line was not understood");
                beach_ = path + '\\' + std::string(l);
            } else if (what == "P" || what == "Q") {
                Box b; b.kind = what == "P" ? kList : kSolid; const int count = what == "P" ? 12 : 6; bool good = hex(word(l), b.number);
                for (int k = 0; good && k < count; ++k) { const std::string_view v = word(l); const auto r = std::from_chars(v.data(), v.data() + v.size(), b.v[k]); good = r.ec == std::errc{} && r.ptr == v.data() + v.size() && std::isfinite(b.v[k]); }
                for (int k = 0; good && k < 3; ++k) good = b.v[k] <= b.v[k + 3] && (count == 6 || b.v[k + 6] <= b.v[k + 9]);
                if (!good || !l.empty()) return stop("a line was not understood");
                boxes_.push_back(b);
            } else return stop("a line was not understood");
        }
        if (files_.empty()) return stop("there is nothing to exchange");
        at_ = At::opening; return true;
    }
    // Once a frame. True: the job has just come to its end (news() tells how).
    bool step(const SwapGame& g)
    {
        switch (at_) {
        case At::opening: return open(g);
        case At::leaving: return leave(g);
        case At::going: return go(g);
        case At::painting: return paint(g);
        case At::coming: return come(g);
        default: return false;
        }
    }

    // Where a list is wanted from and how big it is, out of its P line, as the game works it out: the middle of the first box, its shortest half and 50 m
    // squared; half of what it holds + 1.5 m in whole metres above, how far that lies from the middle below.
    static void list_box(const float* v, float* middle, float& reach, uint32_t* size)
    {
        float half = 1e9f;
        for (int k = 0; k < 3; ++k) {
            middle[k] = (v[k] + v[k + 3]) * .5f; half = std::min(half, (v[k + 3] - v[k]) * .5f);
            const int off = static_cast<int>(std::floor((v[k + 6] + v[k + 9]) * .5f - middle[k] + .5f)); size[k] = static_cast<uint32_t>((v[k + 9] - v[k + 6]) * .5f + 1.5f) << 16 | (static_cast<uint32_t>(off) & 0xFFFF);
        }
        reach = (half + 50.f) * (half + 50.f);
    }
    // The same for a solid and its Q line: half its diagonal and 150 m; its three halves in one number.
    static void solid_box(const float* v, float* middle, float& reach, uint32_t* size)
    {
        float sum = 0; uint32_t s[3];
        for (int k = 0; k < 3; ++k) { middle[k] = (v[k] + v[k + 3]) * .5f; const float h = (v[k + 3] - v[k]) * .5f; sum += h * h; s[k] = static_cast<uint32_t>(h + 1.5f); }
        reach = (std::sqrt(sum) + 150.f) * (std::sqrt(sum) + 150.f); size[0] = s[0] | s[1] << 11 | s[2] << 22;
    }

private:
    struct File { uint32_t kind = 0, brief = 0, slot = SwapGame::kNone, raw = SwapGame::kNone; uint64_t number = 0; std::string path; bool was = false, fresh = false; };
    struct Box { uint32_t kind = 0; uint64_t number = 0; float v[12]{}; };
    struct Off { uint32_t kind, slot; float reach; bool was; int calm = 0; };       // taken off the stage: how far it reached, was it in memory, for how many pictures it has been off
    struct List { uint64_t number; uint32_t brief; };
    std::vector<File> files_; std::vector<List> stands_; std::vector<Box> boxes_; std::vector<Off> off_; std::string beach_; News news_; At at_ = At::rest; size_t next_ = 0; int turn_ = 0, last_ = 0, rest_ = 0, moved_ = 0, copied_ = 0; uint32_t kept_ = 0, least_ = 0; std::vector<uint32_t> squares_;

    static std::string_view word(std::string_view& l) { while (!l.empty() && l[0] == ' ') l.remove_prefix(1); const size_t n = std::min(l.find(' '), l.size()); const std::string_view w = l.substr(0, n); l.remove_prefix(std::min(n + 1, l.size())); return w; }
    static bool hex(std::string_view w, uint64_t& v) { const auto r = std::from_chars(w.data(), w.data() + w.size(), v, 16); return !w.empty() && r.ec == std::errc{} && r.ptr == w.data() + w.size(); }
    bool stop(const char* why) { news_.error = why; at_ = At::done; return false; }
    bool end(const char* why) { news_.error = why; news_.files = static_cast<uint32_t>(files_.size()); at_ = At::done; return true; }
    uint32_t place(uint32_t kind, uint64_t number) const { for (const File& f : files_) if (f.kind == kind && f.number == number) return f.slot; return SwapGame::kNone; }
    void take_off(const SwapGame& g, uint32_t kind, uint32_t slot)
    {
        for (const Off& o : off_) if (o.kind == kind && o.slot == slot) return;
        const float r = g.reach(kind, slot, nullptr), never = -1.f;
        off_.push_back({kind, slot, r, g.in_memory(kind, slot)}); (void)g.reach(kind, slot, &never);
    }
    bool open(const SwapGame& g)
    {
        if (!next_ && g.room() < files_.size()) return end("the game has no numbers left for new files until it is started anew"); // nothing has been touched yet
        for (int k = 0; (k < kOpenAtOnce || g.time()) && next_ < files_.size(); ++k, ++next_) {
            File& f = files_[next_]; f.slot = g.slot(f.kind, f.number, f.brief);
            f.fresh = f.slot == SwapGame::kNone && f.kind == kPicture;
            if (f.slot == SwapGame::kNone && !f.fresh) return end("a file is new to the game"); // nothing has been touched yet: the map is as it was
            f.raw = g.announce(f.path.c_str());
            if (f.raw == SwapGame::kNone) return end("a file could not be opened");
        }
        if (next_ < files_.size()) return false;
        for (const Box& b : boxes_) if (place(b.kind, b.number) == SwapGame::kNone) return end("a box without its file");
        for (const List& l : stands_) if (const uint32_t s = g.slot(kList, l.number, l.brief); s != SwapGame::kNone) take_off(g, kList, s);
        for (File& f : files_) {
            if (f.kind == kPicture) continue;
            f.was = g.in_memory(f.kind, f.slot);
            if (f.kind == kList || f.kind == kSolid) take_off(g, f.kind, f.slot);
            if (f.kind != kTypes) continue;
            uint32_t who[1024]; const int n = g.users(kTypes, f.slot, who, 1024); for (int i = 0; i < n; ++i) take_off(g, kList, who[i]);
        }
        // A list cannot leave while another one names it as its parent: they go with it, and theirs too.
        for (size_t i = 0; i < off_.size(); ++i) if (off_[i].kind == kList) { uint32_t who[1024]; const int n = g.users(kList, off_[i].slot, who, 1024); for (int k = 0; k < n; ++k) take_off(g, kList, who[k]); }
        at_ = At::leaving; turn_ = rest_ = moved_ = 0; least_ = UINT32_MAX; return false;
    }
    bool leave(const SwapGame& g)                                                     // the lists and solids go
    {
        // They go when all of them are off the stage, in one moment, a parent with its children (leavers.hpp). One that does not leave the stage is waited for no longer than kHurry; when nothing at all has gone for kStill, the
        // rest stays: a list that something holds must not hold up every Save.
        ++turn_; uint32_t n = 0, on = 0; for (Off& o : off_) if (g.on_stage(o.kind, o.slot)) o.calm = 0, ++on; else ++o.calm;
        rest_ = on ? 0 : rest_ + 1; n = on;
        for (const Off& o : off_) if (o.calm && g.in_memory(o.kind, o.slot)) { if (rest_ >= kRest || (turn_ > kHurry && o.calm >= kRest)) g.drop(o.kind, o.slot); ++n; }
        if (n < least_) { least_ = n; moved_ = turn_; }
        if (n && turn_ < kLeave && (turn_ < kHurry + kStill || turn_ - moved_ < kStill)) return false;
        news_.stayed = n; at_ = At::going; turn_ = last_ = 0; kept_ = 0; return false;
    }
    bool go(const SwapGame& g)                                                        // the files go, then the new ones take their places
    {
        ++turn_; uint32_t n = 0; news_.held.clear();
        for (const File& f : files_) {
            if (f.kind == kPicture || !g.in_memory(f.kind, f.slot)) continue;
            g.drop(f.kind, f.slot);
            if (++n <= 4) news_.held += (news_.held.empty() ? "" : " ") + f.path.substr(f.path.rfind('\\') + 1);
        }
        if (n != kept_) kept_ = n, last_ = turn_;
        if (n && turn_ < kGo && turn_ - last_ < kStuck) return false;
        news_.left = n;                                                               // still held by something: they show their old shape until the game lets go of them
        for (File& f : files_) {
            if (f.fresh) { f.slot = g.sign(f.kind, f.raw); ++(f.slot == SwapGame::kNone ? news_.left : news_.fresh); continue; }
            if (!g.put(f.kind, f.slot, f.raw)) ++news_.left;
        }
        for (const Box& b : boxes_) {
            const uint32_t s = place(b.kind, b.number); float middle[3], reach; uint32_t size[3]{}; if (b.kind == kList) list_box(b.v, middle, reach, size); else solid_box(b.v, middle, reach, size);
            g.box(b.kind, s, middle, size);
            for (Off& o : off_) if (o.kind == b.kind && o.slot == s) o.reach = b.kind == kList ? reach : std::max(o.reach, reach);
        }
        for (const Off& o : off_) (void)g.reach(o.kind, o.slot, &o.reach);
        at_ = At::painting; turn_ = 0; next_ = 0; return false;
    }
    bool paint_next(const SwapGame& g)                                                // the pictures the game holds, a little in each frame; false: none left
    {
        for (; next_ < files_.size(); ++next_) {
            File& f = files_[next_]; if (f.kind != kPicture || f.fresh || f.was || !g.in_memory(f.kind, f.slot)) continue;
            f.was = true;
            if (g.paint(f.kind, f.slot, f.path.c_str())) ++news_.painted;
            else { if (++news_.left <= 4) news_.held += (news_.held.empty() ? "" : " ") + f.path.substr(f.path.rfind('\\') + 1); }
            if (!g.time()) { ++next_; return true; }
        }
        return false;
    }
    bool paint(const SwapGame& g)
    {
        if (paint_next(g)) return false;
        if (!beach_.empty() && !g.beach(beach_.c_str())) ++news_.left;
        if (news_.fresh) g.squares();
        squares_.clear(); for (const File& f : files_) if (f.kind == kPicture && f.slot != SwapGame::kNone) squares_.push_back(f.slot);
        copied_ = squares_.empty() ? -1 : 0; if (!copied_) (void)g.copies(Copies::bring, squares_.data(), squares_.size());
        at_ = At::coming; turn_ = 0; next_ = 0; return false;
    }
    bool come(const SwapGame& g)                                                      // until everything that stood there stands there again
    {
        if (++turn_ % 3) return false;
        uint32_t n = 0; for (const Off& o : off_) n += o.was && g.on_stage(o.kind, o.slot) && !g.in_memory(o.kind, o.slot);
        if (next_ >= files_.size()) next_ = 0;                                        // each time from the first one: squares come one by one
        if (!copied_ && turn_ >= 6 && !paint_next(g) && (turn_ >= kBring || g.copies(Copies::there, squares_.data(), squares_.size()))) { (void)g.copies(Copies::again, squares_.data(), squares_.size()); copied_ = turn_; }
        if ((n || turn_ < 30 || !copied_ || (copied_ > 0 && turn_ < copied_ + kCopy)) && turn_ < kCome) return false;
        if (paint_next(g)) return false;                                              // a square of the sea that was on its way from the disk while its file was exchanged
        if (copied_ > 0) (void)g.copies(Copies::over, squares_.data(), squares_.size());
        copied_ = -1;
        news_.lists = static_cast<uint32_t>(off_.size()); return end(n ? "some places are still coming" : "");
    }
};
}
