// arches.cpp: the arches of rock for the builder (arches.py)
#include "arches.hpp"
extern "C" __declspec(dllexport) int arch_count() { return int(arches::kDesigns.size()); }
// Grows one arch into <out>: how many points and triangles, then place (3 floats), facing, the way the pictures run, shares of the grounds (one word each), two layouts and light + warmth (2 floats each), the triangles
// (3 short numbers each); behind them the solid one: how many points and triangles, points (3 floats), triangles (3 numbers). Gives back the bytes; 0: it could not be made, or there is not room enough.
extern "C" __declspec(dllexport) int arch(int which, unsigned char* out, int room)
{
    using namespace arches; if (which < 0 || which >= int(kDesigns.size())) return 0; Made m; if (!make(kDesigns[which], m)) return 0;
    const size_t n = m.p.size(), t = m.t.size(), all = 8 + n * 48 + t * 6 + 8 + m.firm.p.size() * 12 + m.firm.t.size() * 12; if (all > size_t(room)) return 0; unsigned char* at = out;
    const auto put = [&](const void* p, size_t size) { std::memcpy(at, p, size); at += size; }; const auto counts = [&](size_t a, size_t b) { const int c[2] = {int(a), int(b)}; put(c, 8); };
    counts(n, t); for (const Point& q : m.p) put(&q.p, 12); for (const Point& q : m.p) put(&q.n, 4); for (const Point& q : m.p) put(&q.t, 4); for (const Point& q : m.p) put(&q.mix, 4); for (const Point& q : m.p) put(&q.u1, 8); for (const Point& q : m.p) put(&q.u2, 8); for (const Point& q : m.p) put(&q.shade, 8);
    put(m.t.data(), t * 6); counts(m.firm.p.size(), m.firm.t.size()); put(m.firm.p.data(), m.firm.p.size() * 12); put(m.firm.t.data(), m.firm.t.size() * 12); return int(at - out);
}
