#ifndef __ASSET_DECLARATION
#define __ASSET_DECLARATION

#include "assets/AssetKey.h"
#include <cstddef>
#include <cstdint>
#include <span>
#include <string_view>

namespace zorynth {
constexpr int MaxAssetTags = 32;

enum class AssetTag : std::uint8_t {
  Character,
};

constexpr std::uint32_t ToMask(AssetTag tag) {
  return 1u << static_cast<int>(tag);
}

constexpr bool HasTag(std::uint32_t tags, AssetTag tag) {
  return (tags & ToMask(tag)) != 0;
}

constexpr bool IsAssetNameCharacter(char character) {
  return (character >= 'a' && character <= 'z') ||
         (character >= '0' && character <= '9') || character == '_';
}

constexpr bool IsValidAssetName(std::string_view name) {
  if (name.empty()) {
    return false;
  }
  for (const char character : name) {
    if (!IsAssetNameCharacter(character)) {
      return false;
    }
  }
  return true;
}

template <typename T> class AssetDeclaration {
public:
  consteval AssetDeclaration(std::string_view path, std::string_view name,
                             std::uint32_t tags = 0)
      : m_path(path), m_name(name), m_tags(tags), m_key(path) {
    if (!IsValidAssetName(name)) {
      throw "AssetDeclaration: name must be lowercase letters, digits or '_'";
    }
  }

  constexpr std::string_view GetPath() const { return m_path; }
  constexpr std::string_view GetName() const { return m_name; }
  constexpr std::uint32_t GetTags() const { return m_tags; }
  constexpr bool HasTag(AssetTag tag) const {
    return zorynth::HasTag(m_tags, tag);
  }
  constexpr AssetKey<T> GetKey() const { return m_key; }

private:
  std::string_view m_path;
  std::string_view m_name;
  std::uint32_t m_tags;
  AssetKey<T> m_key;
};

template <typename T>
constexpr bool
HasUniqueDeclarations(std::span<const AssetDeclaration<T> *const> list) {
  for (std::size_t first = 0; first < list.size(); first++) {
    for (std::size_t second = first + 1; second < list.size(); second++) {
      const AssetDeclaration<T> &a = *list[first];
      const AssetDeclaration<T> &b = *list[second];
      if (a.GetPath() == b.GetPath() || a.GetName() == b.GetName() ||
          a.GetKey() == b.GetKey()) {
        return false;
      }
    }
  }
  return true;
}
} // namespace zorynth

#endif // __ASSET_DECLARATION
