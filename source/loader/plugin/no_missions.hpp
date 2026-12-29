// no_missions.hpp (part of atlasvi_loader.cpp): the old land as it is, without its missions (the setting "missions = off"). The first half: which programs never start.
// A mission is a program of its own, and so is the little scene at its place that leads into it. The game starts both by name, through the one function every start by name goes
// through (bare_map.inl hangs on it); for a name on the list that function answers "no thread". The game asks once when the player comes near and then leaves it: nothing begins,
// the player walks on. Seen in the game with a new story: at both first places nothing started, and the rest of the land went on (shops, scenes of the street, hideouts).
// (Taken in by atlasvi_loader.cpp inside its own namespace, after the standard headers it needs: <algorithm>, <atomic>, <cstdint>, <iterator>, <string_view>.)
#pragma once
#include "mission_names.hpp"
namespace missions {
inline bool g_off = false; // the setting: the old land without its missions
inline bool g_clean = false; // the setting "clean", for a bare map: nothing of the old land comes into being, where a bare map alone lets it come and keeps it away
inline std::atomic<uint32_t> g_held{0}; // starts of missions and lead-ins that were held back
inline std::atomic<bool> g_arrived{false}; // the map's script has said "the player is in the map"
inline void read(std::wstring_view text) { g_off = text == L"off" || text == L"0" || text == L"no" || text == L"none"; }
inline void read_clean(std::wstring_view text) { g_clean = text == L"1" || text == L"on" || text == L"yes"; }
inline bool is_one(uint32_t name) noexcept { return std::binary_search(std::begin(kPrograms), std::end(kPrograms), name); }
// Both maps are best used with a save with the story finished. How far the save's story is (in per cent) the game says itself, once it runs: no_missions.inl listens.
// `story_of`: is this the game's word about the story, and how much. `g_story_note`: the file the number is written into (the setting "story_note"), for whoever started the game.
constexpr uint32_t kStory = 0xAE6E9C22; // the category "story", its name as a number
inline wchar_t g_story_note[520]{};
inline bool story_of(const uint64_t* args, int32_t count, float& percent) noexcept
{
    if (!args || count < 2 || static_cast<uint32_t>(args[0]) != kStory) return false;
    std::memcpy(&percent, &args[1], 4); return percent >= 0.0f && percent <= 100.0f; // also refuses "not a number"
}
// On a clean map one program of the game is let in all the same: the one that plays the short scene after loading (the figure at its place for a moment). The game's main
// script waits a full minute for it, and until then the phone cannot be opened: without it the phone came about 75 seconds after the arrival, with it after about 16.
// It starts once, and on a clean map it has nothing of the old land to show: it moves the figure through one animation and ends its own black picture.
constexpr uint32_t kLoadInScene = 0xFE9E9CD7;
inline std::atomic<uint32_t> g_scene_let_in{0};
inline bool g_scene = true; // the setting "load_scene": off = that program is held back too
inline void read_scene(std::wstring_view t) { g_scene = !(t == L"off" || t == L"0" || t == L"no"); }
inline bool let_in(uint32_t name) noexcept { if (!g_clean || !g_scene || name != kLoadInScene) return false; g_scene_let_in.fetch_add(1, std::memory_order_relaxed); return true; }
inline bool held_back(uint32_t name) noexcept { if (!g_off || !is_one(name)) return false; g_held.fetch_add(1, std::memory_order_relaxed); return true; }
} // namespace missions
