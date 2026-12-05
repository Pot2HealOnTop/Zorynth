#ifndef __SOFT_ASSET
#define __SOFT_ASSET

#include "assets/AssetHandle.h"
#include "assets/AssetKey.h"
#include "assets/AssetManager.h"
#include <cstdint>
#include <type_traits>

namespace zorynth {
template <typename T> class SoftAsset {
public:
  constexpr SoftAsset() = default;
  constexpr SoftAsset(AssetKey<T> key) : m_key(key) {}
  template <typename U>
    requires std::is_same_v<U, T>
  SoftAsset(const AssetHandle<U> &handle)
      : m_key(handle.IsValid()
                  ? AssetKey<T>::FromValue(handle.Get().GetKeyValue())
                  : AssetKey<T>()) {}

  constexpr AssetKey<T> GetKey() const { return m_key; }
  constexpr bool IsNull() const { return m_key.IsNull(); }

  bool IsLoaded(const AssetManager &assets) const {
    return assets.IsLoaded(m_key);
  }

  [[nodiscard]] AssetHandle<T> Lock(const AssetManager &assets) const {
    return assets.Lock(m_key);
  }

  [[nodiscard]] AssetHandle<T> Load(AssetManager &assets) const {
    return assets.Load(m_key);
  }

  constexpr bool operator==(const SoftAsset &) const = default;

private:
  friend class AssetManager;
  friend class FieldVisitor;

  static SoftAsset FromKeyValue(std::uint64_t value) {
    return SoftAsset(AssetKey<T>::FromValue(value));
  }

  AssetKey<T> m_key;
};
} // namespace zorynth

#endif // __SOFT_ASSET
