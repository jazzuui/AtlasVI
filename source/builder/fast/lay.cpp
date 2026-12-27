// lay.dll: puts the elements of a picture (row by row) into the order the game keeps them in
#include <cstdint>
#include <cstring>
extern "C" __declspec(dllexport) void lay(uint8_t* out, const uint32_t* place, int n, int size, const uint8_t* in) {
  if (size == 2) for (int i = 0; i < n; ++i) std::memcpy(out + 2ull * place[i], in + 2ull * i, 2); else if (size == 4) for (int i = 0; i < n; ++i) std::memcpy(out + 4ull * place[i], in + 4ull * i, 4);
  else if (size == 8) for (int i = 0; i < n; ++i) std::memcpy(out + 8ull * place[i], in + 8ull * i, 8); else for (int i = 0; i < n; ++i) std::memcpy(out + (size_t)size * place[i], in + (size_t)size * i, size);
}
