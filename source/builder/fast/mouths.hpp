// mouths.hpp: the mouths of tunnels, for the solid ground (land.cpp). The drawn pieces (grid.cpp) stay whole in the files: AtlasVI's plugin opens them at the mouths while the
// game runs, in the editor and when a finished map is played, and closes them again when a tunnel is changed. A gap in the file itself could not be closed: a hole stayed in the hill.
// The land is one height a place: at the mouth of a tunnel it jumps from the road's height to the hill's, and that step would stand across the opening. So the triangles of
// the step are left out there, by the same rule the editor uses on its live pieces: a mouth is (x, y) = the middle of the opening in the world's metres, (nx, ny) = the way
// INTO the hill (length 1), half = half the width of the opening. For a triangle's three corners p: along = (p.x - x) * nx + (p.y - y) * ny, side = |(p.x - x) * ny -
// (p.y - y) * nx|; it goes when the smallest along is <= 0, the largest along is > 0 and the smallest side is < half. The list is set once for a build (set_mouths).
#pragma once
#include <vector>
#include <cmath>
#include <algorithm>
struct Mouth { double x, y, nx, ny, half; };
inline std::vector<Mouth>& mouths() { static std::vector<Mouth> m; return m; }
inline bool mouth_takes(const double p[3][2]) // three corners in the world's metres
{
    for (const Mouth& m : mouths()) {
        double lo = 1e18, hi = -1e18, side = 1e18;
        for (int k = 0; k < 3; k++) { const double dx = p[k][0] - m.x, dy = p[k][1] - m.y, along = dx * m.nx + dy * m.ny; lo = std::min(lo, along); hi = std::max(hi, along); side = std::min(side, std::fabs(dx * m.ny - dy * m.nx)); }
        if (lo <= 0 && hi > 0 && side < m.half) return true;
    }
    return false;
}
inline bool mouth_near(double x0, double y0, double x1, double y1, double more) // is a mouth in this box of the world, or `more` metres beside it?
{
    for (const Mouth& m : mouths()) { const double r = m.half + more; if (m.x > x0 - r && m.x < x1 + r && m.y > y0 - r && m.y < y1 + r) return true; }
    return false;
}
