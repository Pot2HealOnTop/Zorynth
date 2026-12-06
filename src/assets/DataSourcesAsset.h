#ifndef __DATA_SOURCES_ASSET
#define __DATA_SOURCES_ASSET

#include "assets/Asset.h"
#include "assets/AssetKey.h"
#include "data/DynamicDataSourceDeclaration.h"
#include "yaml/YamlDocument.h"
#include "yaml/YamlNode.h"
#include <memory>
#include <string_view>

namespace zorynth {
class AssetManager;

class DataSourcesAsset : public Asset {
public:
  static constexpr int MaxSources = 32;
  static constexpr std::string_view TypeKey = "type";
  static constexpr std::string_view ValueKey = "value";
  static constexpr std::string_view FilterKey = "filter";
  static constexpr std::string_view ParamsKey = "params";

  explicit DataSourcesAsset(AssetKey<DataSourcesAsset> key);
  ~DataSourcesAsset() override;

  [[nodiscard]] bool Load(std::string_view path, AssetManager &assets);

  int GetSourceCount() const { return m_valueCount + m_filteredCount; }

private:
  class ValueDeclaration;

  void AddSource(YamlNode name, YamlNode description, AssetManager &assets);
  void AddValueSource(YamlNode name, YamlNode description,
                      AssetManager &assets);
  void AddFilteredSource(YamlNode name, YamlNode description);
  void CheckCapacity(YamlNode name) const;

  YamlDocument m_document;
  std::unique_ptr<ValueDeclaration> m_values[MaxSources];
  int m_valueCount = 0;
  std::unique_ptr<FilteredDataSourceDeclaration> m_filtered[MaxSources];
  int m_filteredCount = 0;
};
} // namespace zorynth

#endif // __DATA_SOURCES_ASSET
