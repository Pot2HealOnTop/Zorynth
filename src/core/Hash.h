#ifndef __HASH
#define __HASH

#include <cstdint>
#include <string_view>

namespace zorynth {
constexpr std::uint64_t HashFnv1a(std::string_view text) {
  constexpr std::uint64_t OffsetBasis = 0xcbf29ce484222325;
  constexpr std::uint64_t Prime = 0x100000001b3;

  std::uint64_t hash = OffsetBasis;
  for (const char character : text) {
    hash ^= static_cast<unsigned char>(character);
    hash *= Prime;
  }
  return hash;
}
} // namespace zorynth

#endif // __HASH
