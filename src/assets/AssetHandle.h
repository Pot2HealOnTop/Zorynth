#ifndef __ASSET_HANDLE
#define __ASSET_HANDLE

#include "assets/Asset.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include <source_location>
#include <type_traits>
#include <utility>

namespace zorynth {
class AssetManager;

template <typename T> class AssetHandle {
  static_assert(!std::is_const_v<T>,
                "AssetHandle<const T> is not allowed, access is already const");

public:
  AssetHandle() = default;

  AssetHandle(const AssetHandle &other) : m_handle(other.m_handle) {
    AddUse();
  }

  AssetHandle(AssetHandle &&other) noexcept
      : m_handle(std::exchange(other.m_handle, {})) {}

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  AssetHandle(const AssetHandle<U> &other) : m_handle(other.m_handle) {
    AddUse();
  }

  template <typename U>
    requires std::is_convertible_v<U *, T *>
  AssetHandle(AssetHandle<U> &&other) noexcept
      : m_handle(std::exchange(other.m_handle, {})) {}

  AssetHandle &operator=(AssetHandle other) noexcept {
    std::swap(m_handle, other.m_handle);
    return *this;
  }

  ~AssetHandle() { Reset(); }

  void Reset() {
    const Handle<const T> handle = std::exchange(m_handle, {});
    if (handle.IsValid()) {
      AsAsset(handle.Get()).RemoveUse();
    }
  }

  const T &Get(const std::source_location &location =
                   std::source_location::current()) const {
    return m_handle.Get(location);
  }
  const T *operator->() const { return &Get(); }
  const T &operator*() const { return Get(); }

  bool IsValid() const { return m_handle.IsValid(); }
  explicit operator bool() const { return IsValid(); }
  Handle<const T> GetHandle() const { return m_handle; }

  template <typename U> bool operator==(const AssetHandle<U> &other) const {
    return m_handle == other.m_handle;
  }

private:
  template <typename> friend class AssetHandle;
  friend class AssetManager;

  explicit AssetHandle(const T &asset)
      : m_handle(Handle<const T>::From(asset)) {
    if (!m_handle.IsValid()) {
      Fatal("AssetHandle: asset is not in a registry");
    }
    AddUse();
  }

  static const Asset &AsAsset(const T &asset) {
    static_assert(std::is_base_of_v<Asset, T>,
                  "T must derive from zorynth::Asset");
    return asset;
  }

  void AddUse() const {
    if (m_handle.IsValid()) {
      AsAsset(m_handle.Get()).AddUse();
    }
  }

  Handle<const T> m_handle;
};

template <typename T> struct HandledAsset {
  using Type = void;
};

template <typename T> struct HandledAsset<AssetHandle<T>> {
  using Type = T;
};
} // namespace zorynth

#endif // __ASSET_HANDLE
