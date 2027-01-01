// skins.inl: rock arches that somebody paints. The game draws every arch of one shape out of the same file, so paint on it would show on all of them: a painted arch is a copy of its own, a skin. The game knows kSkins spare
// files for such copies from its start on (arches.py). What is kept of one: the arch it is a copy of, and the shares of its four grounds at each of its points: rock, rock seen from the other side, grass, and what grows on it.
constexpr int kShapes = 24, kSkinRow = kArchRoom - kShapes, kSkins = kSkinRow * kArchKinds; // of the 32 names for each kind of rock the first 24 are for shapes, the others for skins
struct Skin { uint64_t of = 0; std::vector<uint32_t> mix; }; using Skins = std::array<Skin, kSkins + 1>; Skins g_skins; // [n]: what a thing with skin n shows. mix: empty = as the arch grew
using SkinStroke = std::unordered_map<int, Skin>; std::optional<SkinStroke> g_stroke_skins; void skins_changed(); bool skin_ready(int n); // the ones that changed in this step, as they were before
uint64_t skin_model(int n) { return kArches[(n - 1) / kSkinRow * kArchRoom + kShapes + (n - 1) % kSkinRow]; }
uint64_t shown_model(const Thing& t) { return skin_ready(t.skin) ? skin_model(t.skin) : t.model; } // what stands for it in the game: its own copy, and until that is there the arch as it came
int skin_no(uint64_t model) { const int a = arch_no(model); return a < 0 || a % kArchRoom < kShapes ? 0 : a / kArchRoom * kSkinRow + a % kArchRoom - kShapes + 1; } // which skin this number of the game belongs to, 0: none
int shape_of(uint64_t model) { const int a = arch_no(model); return a < 0 || a % kArchRoom >= kShapes ? -1 : a % kArchRoom; } int rock_of(uint64_t model) { const int a = arch_no(model); return a < 0 ? -1 : a / kArchRoom; }
std::string arch_file(uint64_t model) { static constexpr const char* cell[] = {"n16_w05", "n15_w06", "n16_w06"}; const int a = arch_no(model); if (a < 0) return ""; char t[24]; std::snprintf(t, sizeof t, "%s_%03d_hd", cell[a / 64], a % 64 + 1); return t; } // the name of its file
uint32_t short_of(const std::string& name) { uint32_t h = 0; for (const char c : name) { h += static_cast<uint8_t>(c); h += h << 10; h ^= h >> 6; } h += h << 3; h ^= h >> 11; return h + (h << 15); } // and the game's short number for it
Skin& touch_skin(int n) { if (!g_stroke_skins) g_stroke_skins.emplace(); g_stroke_skins->try_emplace(n, g_skins[static_cast<size_t>(n)]); return g_skins[static_cast<size_t>(n)]; }
std::vector<int> skins_worn() { std::vector<int> o; for (const Thing& t : g_things) if (t.skin && std::find(o.begin(), o.end(), t.skin) == o.end()) o.push_back(t.skin); std::sort(o.begin(), o.end()); return o; }

// ---- the shares ----
void shares_of(uint32_t m, float* o) { float left = 255; for (int k = 0; k < 3; ++k) { o[k] = static_cast<float>(m >> 8 * k & 255); left -= o[k]; } o[3] = std::max(0.f, left); }
uint32_t shares_in(const float* v) // whole numbers again; the fourth share is what the three leave of 255
{
    int q[3], sum = 0; for (int k = 0; k < 3; ++k) sum += q[k] = std::clamp(static_cast<int>(std::lround(v[k])), 0, 255); while (sum > 255) { --*std::max_element(q, q + 3); --sum; } if (v[3] < .5f && sum < 255) *std::max_element(q, q + 3) += 255 - sum; /* nothing grows here: no share for it out of rounding */
    return 0xFF000000u | static_cast<uint32_t>(q[0]) | static_cast<uint32_t>(q[1]) << 8 | static_cast<uint32_t>(q[2]) << 16;
}
bool holds_on_rock(int soil) { return soil != Sand_ && soil != Moss_; } // an arch carries grass, leaves and its own rock
void skin_wants(int soil, uint32_t grown, const float* face, float x, float y, float vary, float* o) // the shares this kind of paint wants at a point. grown: as the arch grew; face: which way it looks. Rock of any kind: its own rock shows again
{
    for (int k = 0; k < 4; ++k) o[k] = 0; if (soil == Before_) { shares_of(grown, o); return; }
    if (soil >= Stone_) { float a = static_cast<float>(grown & 255), b = static_cast<float>(grown >> 8 & 255); if (a + b < 24) { const auto much = [](float v) { return std::pow(std::clamp((std::fabs(v) - .5773f) / .4227f, 0.f, 1.f), .8f) + 1e-4f; }; float f[3] = {std::fabs(face[0]), std::fabs(face[1]), std::fabs(face[2])}; std::sort(f, f + 3); a = much(f[2]); b = much(f[1]); } /* it grew under grass: how much of the rock comes from the side it faces most, and from the next one? as arches.hpp does it */ o[0] = 255 * a / (a + b); o[1] = 255 - o[0]; return; }
    float s[4]; mix_of(soil, x, y, vary, s); o[3] = 255 * s[Jungle_]; o[2] = 255 - o[3];
}

// ---- in the plan ----
std::string skins_text(std::string* bin) // the plan's part says which there are; what they are stands in skins.bin: "SKN1", how many, then each: its number, how many points, the arch, a word a point
{
    const std::vector<int> l = skins_worn(); bin->clear(); if (l.empty()) return ""; const auto put_ = [&](const auto& v) { bin->append(reinterpret_cast<const char*>(&v), sizeof v); }; *bin = "SKN1"; put_(static_cast<uint32_t>(l.size())); std::string o;
    for (const int n : l) { const Skin& k = g_skins[static_cast<size_t>(n)]; put_(static_cast<uint32_t>(n)); put_(static_cast<uint32_t>(k.mix.size())); put_(k.of); bin->append(reinterpret_cast<const char*>(k.mix.data()), k.mix.size() * 4); o += (o.empty() ? "" : ", ") + std::to_string(n); }
    return "{\"file\": \"skins.bin\", \"n\": [" + o + "]}";
}
bool read_skins(const std::string& b, Skins& to)
{
    uint32_t many = 0; if (b.size() < 8 || std::memcmp(b.data(), "SKN1", 4) != 0) return false; std::memcpy(&many, b.data() + 4, 4); size_t at_ = 8; if (many > kSkins) return false;
    for (uint32_t i = 0; i < many; ++i) { uint32_t n[2]; uint64_t of; if (b.size() - at_ < 16) return false; std::memcpy(n, b.data() + at_, 8); std::memcpy(&of, b.data() + at_ + 8, 8); at_ += 16; if (!n[0] || n[0] > static_cast<uint32_t>(kSkins) || n[1] > 65535 || (b.size() - at_) / 4 < n[1]) return false; Skin& k = to[n[0]]; k.of = of; k.mix.resize(n[1]); if (n[1]) std::memcpy(k.mix.data(), b.data() + at_, 4ull * n[1]); at_ += 4ull * n[1]; }
    return at_ == b.size();
}
void load_skins(const J& q, const std::wstring& dir) // after the things. An arch whose paint cannot be found is there without it
{
    g_skins = {}; std::string b; const bool good = q["n"].a.empty() || (read_all(dir + L"\\skins.bin", b) && read_skins(b, g_skins)); if (!good) { g_skins = {}; log("[Sculptor] the painted arches cannot be read: they are there without their paint"); }
    for (Thing& t : g_things) if (t.skin && g_skins[static_cast<size_t>(t.skin)].of != t.model) t.skin = 0; skins_changed();
}
