// lowered.inl: the pieces of ground with a point every 16 m stand a little lower wherever they would rise above the land, so that they throw no shadow on the ground one sees (why, and the rule itself: the builder's fast\lower.hpp). Here a loaded piece does the same while its land is being changed.
#if __has_include("../builder-rock/fast/lower.hpp")
#include "../builder-rock/fast/lower.hpp" // the version that is being worked on
#else
#include "../builder/fast/lower.hpp"
#endif
float base_at(int x, int y); // editor.inl: the ground under everything the user did
constexpr int kDownSquares = 128; constexpr float kDownHalf = 1024; thread_local std::vector<float> g_down; // such a piece is 2048 m wide. For the one that is being bent: how much further down each point of its grid goes than the change of the land there says. Empty: none
bool goes_down(const Tile& t) { return t.kind == kTwin && t.half == kDownHalf; }
float down_at(const V& v) // where a point of the piece stands in that grid; a skirt hangs from the point above it
{
    if (g_down.empty()) return 0; const auto c = [](float a) { return std::clamp(static_cast<int>(std::lround((a + kDownHalf) / lower::kStep)), 0, kDownSquares); }; return g_down[static_cast<size_t>(c(v.v[1]) * (kDownSquares + 1) + c(v.v[0]))];
}
// Only where the land is another one than the piece was built from: a point there stands as low as the rule says for the land of now, whether its file was built with the rule or before there was one. All others stay as they came
void go_down(const Tile& t, const Part& p)
{
    g_down.clear(); if (!goes_down(t) || p.n != kWidePoints) return;
    constexpr int n = kDownSquares, w = n + 1, m = n + 2, per = 64 / lower::kStep, looks = lower::kSide * lower::kSide; const int x0 = static_cast<int>(std::lround(t.x - t.half)), y0 = static_cast<int>(std::lround(t.y - t.half));
    // the fields of the plan with new land, from one before the piece to one behind it; then the squares in them, one more round the piece, and the points at their corners
    const auto is_new = [](int64_t k) { if (g_fit.count(k)) return true; const auto a = g_change.find(k); const auto b = g_built.find(k); const bool c = a != g_change.end(), d = b != g_built.end(); if (c && d) return std::memcmp(a->second.data(), b->second.data(), sizeof a->second) != 0; if (!c && !d) return false; const Field& f = c ? a->second : b->second; return std::any_of(f.begin(), f.end(), [](float v) { return v != 0; }); };
    constexpr int fields = n / per + 2; static thread_local std::vector<uint8_t> fresh_, moved, done; fresh_.assign(fields * fields, 0); bool any = false; for (int j = 0; j < fields; ++j) for (int i = 0; i < fields; ++i) any |= (fresh_[static_cast<size_t>(j * fields + i)] = is_new(key(down(x0) + i - 1, down(y0) + j - 1))) != 0; if (!any) return;
    moved.assign(w * w, 0); done.assign(m * m, 0); g_down.assign(w * w, 0.f); Fresh f; float h[looks], none = 0;
    const auto look = [&](int i, int j) { bool other = false; for (int b = 0; b < lower::kSide; ++b) for (int a = 0; a < lower::kSide; ++a) { const int x = x0 + i * lower::kStep + a * lower::kLook, y = y0 + j * lower::kStep + b * lower::kLook; const auto [now_, built] = f.both(x, y); other |= now_ != built; h[b * lower::kSide + a] = base_at(x, y) + now_; } return other; };
    const auto take = [&](int i, int j) { done[static_cast<size_t>((j + 1) * m + i + 1)] = 1; const auto at = [&](int a, int b) { return a < 0 || b < 0 || a > n || b > n ? &none : &g_down[static_cast<size_t>(b * w + a)]; }; float* const want[4] = {at(i, j), at(i + 1, j), at(i + 1, j + 1), at(i, j + 1)}; lower::square(h, want); };
    for (int j = -1; j <= n; ++j) for (int i = -1; i <= n; ++i) {
        const auto new_at = [&](int a, int b) { return fresh_[static_cast<size_t>(((b + per) / per) * fields + (a + per) / per)] != 0; }; if (!(new_at(i, j) || new_at(std::min(i + 1, n), j) || new_at(i, std::min(j + 1, n)) || new_at(std::min(i + 1, n), std::min(j + 1, n))) || !look(i, j)) continue; // its last looks lie in the next field already
        take(i, j); for (int b = std::max(j, 0); b <= std::min(j + 1, n); ++b) for (int a = std::max(i, 0); a <= std::min(i + 1, n); ++a) moved[static_cast<size_t>(b * w + a)] = 1;
    }
    static thread_local std::vector<V> P; unpack(p, p.was_head.data(), p.was_place.data(), P);
    for (int j = 0; j <= n; ++j) for (int i = 0; i <= n; ++i) {
        const size_t k = static_cast<size_t>(j * w + i); if (!moved[k]) continue; for (int b = j - 1; b <= j; ++b) for (int a = i - 1; a <= i; ++a) if (!done[static_cast<size_t>((b + 1) * m + a + 1)]) { look(a, b); take(a, b); } // all four squares round a point count
        const int x = x0 + i * lower::kStep, y = y0 + j * lower::kStep; const auto [now_, built] = f.both(x, y); const float base = base_at(x, y), lies = std::clamp(base + built - t.z - P[k].v[2], 0.f, lower::kMost); g_down[k] = lower::of(g_down[k], base + now_) - lies;
    }
    for (size_t k = 0; k < g_down.size(); ++k) if (!moved[k]) g_down[k] = 0;
}
