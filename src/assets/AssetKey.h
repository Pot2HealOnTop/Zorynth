#ifndef __ASSET_KEY
#define __ASSET_KEY

#include <cstddef>
#include <cstdint>
#include <string_view>

namespace zorynth {
// FNV-1a 64 bits : déterministe, identique sur tous les compilateurs.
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

constexpr bool IsAssetPathCharacter(char character) {
  return (character >= 'a' && character <= 'z') ||
         (character >= '0' && character <= '9') || character == '_' ||
         character == '-' || character == '.' || character == '/';
}

// Un path canonique est relatif, en minuscules, séparé par '/' et sans segment
// vide, "." ou "..". Un même fichier n'a ainsi qu'un seul path, donc une seule
// key.
constexpr bool IsCanonicalAssetPath(std::string_view path) {
  for (const char character : path) {
    if (!IsAssetPathCharacter(character)) {
      return false;
    }
  }
  while (true) {
    const std::size_t separator = path.find('/');
    const std::string_view segment = path.substr(0, separator);
    if (segment.empty() || segment == "." || segment == "..") {
      return false;
    }
    if (separator == std::string_view::npos) {
      return true;
    }
    path.remove_prefix(separator + 1);
  }
}

// T est le type de l'asset désigné : il empêche de confondre deux types de
// keys, et peut rester un type incomplet.
template <typename T> class AssetKey {
public:
  static constexpr std::uint64_t NullValue = 0;

  constexpr AssetKey() = default;

  // consteval : un throw atteint ici est une erreur de compilation.
  consteval explicit AssetKey(std::string_view path)
      : m_value(HashFnv1a(path)) {
    if (!IsCanonicalAssetPath(path)) {
      throw "AssetKey: path must be relative, lowercase, '/' separated";
    }
    if (m_value == NullValue) {
      throw "AssetKey: path hash is reserved for the null key";
    }
  }

  constexpr std::uint64_t GetValue() const { return m_value; }
  constexpr bool IsNull() const { return m_value == NullValue; }

  constexpr bool operator==(const AssetKey &) const = default;

private:
  std::uint64_t m_value = NullValue;
};
} // namespace zorynth

#endif // __ASSET_KEY
