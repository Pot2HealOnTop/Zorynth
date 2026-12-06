#ifndef __ASSET_MANAGER
#define __ASSET_MANAGER

#include "assets/Asset.h"
#include "assets/AssetDeclaration.h"
#include "assets/AssetHandle.h"
#include "assets/AssetKey.h"
#include "core/Handle.h"
#include "core/ZObjectRegistry.h"
#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>
#include <utility>

namespace zorynth {
enum class AssetTag : std::uint8_t;
template <typename T> class SoftAsset;

using AssetTypeId = const void *;

template <typename T> struct AssetTypeTag {
  static constexpr char Value = 0;
};

template <typename T> constexpr AssetTypeId GetAssetTypeId() {
  return &AssetTypeTag<T>::Value;
}

class AssetManager {
public:
  static constexpr std::size_t MaxAssets = 512;
  static constexpr std::size_t TableSize = MaxAssets * 2;
  static constexpr std::size_t MaxRetiredAssets = 64;
  static constexpr std::size_t MaxRuntimeAssets = 64;

  AssetManager() = default;
  AssetManager(const AssetManager &) = delete;
  AssetManager(AssetManager &&) = delete;
  AssetManager &operator=(const AssetManager &) = delete;
  AssetManager &operator=(AssetManager &&) = delete;
  ~AssetManager() = default;

  void RegisterCatalog();

  template <typename T> void Register(const AssetDeclaration<T> &declaration) {
    Register(declaration.GetKey().GetValue(), declaration.GetPath(),
             declaration.GetName(), declaration.GetTags(),
             GetAssetTypeId<T>());
  }

  template <typename T> SoftAsset<T> RegisterFile(std::string_view path) {
    return SoftAsset<T>::FromKeyValue(RegisterFile(path, GetAssetTypeId<T>()));
  }

  template <typename T>
  int RegisterUnlistedFiles(std::string_view folder,
                            std::string_view extension) {
    return RegisterUnlistedFiles(folder, extension, GetAssetTypeId<T>());
  }

  std::size_t GetRuntimeFileCount() const { return m_runtimePathCount; }
  std::string_view GetRuntimeFile(std::size_t index) const;

  template <typename T> bool Contains(AssetKey<T> key) const {
    return Find(key.GetValue(), GetAssetTypeId<T>()) != nullptr;
  }

  template <typename T> std::string_view GetPath(AssetKey<T> key) const {
    return Get(key.GetValue(), GetAssetTypeId<T>()).Path;
  }

  template <typename T> bool IsLoaded(AssetKey<T> key) const {
    const Entry *entry = Find(key.GetValue(), GetAssetTypeId<T>());
    return entry != nullptr && entry->Instance.IsValid();
  }

  template <typename T> [[nodiscard]] AssetHandle<T> Load(AssetKey<T> key) {
    static_assert(std::is_base_of_v<Asset, T>,
                  "T must derive from zorynth::Asset");
    Entry &entry = GetEntry(key.GetValue(), GetAssetTypeId<T>());
    if (!entry.Instance.IsValid()) {
      OwningHandle<T> instance = OwningHandle<T>::Create(m_registry, key);
      if (!instance->Load(entry.Path, *this)) {
        FatalLoadFailed(entry);
      }
      entry.Instance = std::move(instance);
    }
    return AssetHandle<T>(static_cast<const T &>(entry.Instance.Get()));
  }

  template <typename T> [[nodiscard]] AssetHandle<T> Reload(AssetKey<T> key) {
    Retire(GetEntry(key.GetValue(), GetAssetTypeId<T>()));
    return Load(key);
  }

  template <typename T>
  [[nodiscard]] AssetHandle<T> Lock(AssetKey<T> key) const {
    if (key.IsNull()) {
      return {};
    }
    const Entry &entry = Get(key.GetValue(), GetAssetTypeId<T>());
    if (!entry.Instance.IsValid()) {
      return {};
    }
    return AssetHandle<T>(static_cast<const T &>(entry.Instance.Get()));
  }

  template <typename T> SoftAsset<T> FindByPath(std::string_view path) const {
    return SoftAsset<T>::FromKeyValue(FindKeyByPath(path, GetAssetTypeId<T>()));
  }

  std::uint64_t FindKeyByPath(std::string_view path, AssetTypeId type) const;

  template <typename T> SoftAsset<T> FindByName(std::string_view name) const {
    return SoftAsset<T>::FromKeyValue(
        FindKeyByName(name, GetAssetTypeId<T>()));
  }

  template <typename T>
  std::size_t FindByTag(AssetTag tag, SoftAsset<T> (&found)[MaxAssets]) const {
    std::uint64_t keys[MaxAssets]{};
    const std::size_t count = FindKeysByTag(tag, GetAssetTypeId<T>(), keys);
    for (std::size_t index = 0; index < count; index++) {
      found[index] = SoftAsset<T>::FromKeyValue(keys[index]);
    }
    return count;
  }

  std::size_t CollectUnused();

  std::size_t GetCount() const { return m_count; }
  std::size_t GetRetiredCount() const { return m_retiredCount; }

private:
  struct Entry {
    std::uint64_t Key = AssetKey<Asset>::NullValue;
    std::string_view Path;
    std::string_view Name;
    std::uint32_t Tags = 0;
    AssetTypeId Type = nullptr;
    OwningHandle<Asset> Instance;
  };

  void Register(std::uint64_t key, std::string_view path, std::string_view name,
                std::uint32_t tags, AssetTypeId type);
  std::uint64_t RegisterFile(std::string_view path, AssetTypeId type);
  int RegisterUnlistedFiles(std::string_view folder, std::string_view extension,
                            AssetTypeId type);
  bool IsRegistered(std::string_view path) const;
  std::size_t FindSlot(std::uint64_t key) const;
  const Entry *Find(std::uint64_t key, AssetTypeId type) const;
  const Entry &Get(std::uint64_t key, AssetTypeId type) const;
  Entry &GetEntry(std::uint64_t key, AssetTypeId type);
  std::uint64_t FindKeyByName(std::string_view name, AssetTypeId type) const;
  std::size_t FindKeysByTag(AssetTag tag, AssetTypeId type,
                            std::uint64_t (&keys)[MaxAssets]) const;
  static void InsertSortedByPath(const Entry *(&sorted)[MaxAssets],
                                 std::size_t count, const Entry &entry);
  std::size_t CollectUnusedPass();
  std::size_t CollectUnusedRetired();
  void Retire(Entry &entry);
  [[noreturn]] static void FatalLoadFailed(const Entry &entry);

  ZObjectRegistry m_registry;
  Entry m_entries[TableSize]{};
  std::string m_runtimePaths[MaxRuntimeAssets];
  std::size_t m_runtimePathCount = 0;
  std::size_t m_count = 0;
  OwningHandle<Asset> m_retired[MaxRetiredAssets]{};
  std::size_t m_retiredCount = 0;
};
} // namespace zorynth

#endif // __ASSET_MANAGER
