#ifndef __DATA_ASSET
#define __DATA_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "yaml/YamlHierarchy.h"
#include <filesystem>
#include <string_view>
#include <system_error>

namespace zorynth {
class AssetManager;

template <typename T> class DataAsset : public Asset {
public:
  explicit DataAsset(AssetKey<DataAsset> key) : Asset(key) {}

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets) {
    std::error_code error;
    if (!std::filesystem::is_regular_file(path, error)) {
      return false;
    }
    YamlHierarchy hierarchy;
    hierarchy.Load(path);
    hierarchy.ReadFields(m_value, assets);
    return true;
  }

  const T &GetValue() const { return m_value; }

private:
  T m_value{};
};

template <typename T> struct DataAssetValue {
  using Type = void;
};

template <typename T> struct DataAssetValue<DataAsset<T>> {
  using Type = T;
};
} // namespace zorynth

#endif // __DATA_ASSET
