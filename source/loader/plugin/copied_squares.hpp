// copied_squares.hpp: the sea's pictures lie in squares (square_lists.hpp). The squares round the viewer are copied by the game into one big picture for each grid; a table says which square was
// copied last into which cell, and a cell is copied again only when its square's number is another one (0xBDB130 draws the cells, 0x528CDE0 says each frame which
// square belongs where). A square whose dots we painted over keeps its number: the old one stayed on the sea until the viewer had travelled away and back.
// The way to a fresh copy: the grid's own mark "do not trust the table, look whether the square is in memory" is set, so the game brings all of them; when the changed ones are there, their
// entries in the table are struck out; the next frame copies them, and the mark goes back to what it was.
#pragma once
#include <algorithm>
#include <cstdint>
#include <cstring>
namespace atlasvi {
class CopiedSquares {
public:
    static constexpr uint32_t kNumber = 0x3FFFFF, kStruck = 0x3FFFFE;                // the low 22 bits: the picture's place in the store; all ones: nothing there
    static constexpr size_t kTable = 0x258, kCells = 0x260, kLook = 0x278;           // in a grid: pointer to the table, how many cells (16 bits), the mark
    // the mark: true sets it, false puts back what was there
    void look(uint8_t* grid, bool on)
    {
        if (on && !on_) { was_ = grid[kLook]; of_ = grid; on_ = true; put(grid, 1); }
        else if (!on) { if (on_ && of_ == grid) put(grid, was_); on_ = false; }
    }
    // calls what(entry) for every cell that holds one of these squares; slots must be sorted
    template <class F> static void each(uint8_t* grid, const uint32_t* slots, size_t count, F what)
    {
        uint32_t* table; uint16_t cells; std::memcpy(&table, grid + kTable, sizeof table); std::memcpy(&cells, grid + kCells, sizeof cells);
        if (!table || cells > 4096) return;
        for (uint16_t i = 0; i < cells; ++i) { const uint32_t n = static_cast<const volatile uint32_t*>(table)[i] & kNumber; if (n < kStruck && std::binary_search(slots, slots + count, n)) what(table + i); }
    }
    static void strike(uint32_t* entry) { *static_cast<volatile uint32_t*>(entry) = kStruck; }
private:
    static void put(uint8_t* grid, uint8_t v) { *reinterpret_cast<volatile uint8_t*>(grid + kLook) = v; }
    const uint8_t* of_ = nullptr; uint8_t was_ = 0; bool on_ = false;
};
}
