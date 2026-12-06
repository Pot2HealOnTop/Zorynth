#include "assets/DataSourcesAsset.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"
#include "data/DataSourceValueType.h"
#include "yaml/YamlFieldReader.h"
#include <filesystem>
#include <string>
#include <system_error>

namespace {
std::string Quote(std::string_view text) {
  return "'" + std::string(text) + "'";
}

void CheckKeys(zorynth::YamlNode description, std::string_view firstKey,
               std::string_view secondKey) {
  const int count = description.GetCount();
  for (int index = 0; index < count; index++) {
    const zorynth::YamlNode key = description.GetKey(index);
    if (key.GetScalar() != firstKey && key.GetScalar() != secondKey) {
      key.Fail("unknown key " + Quote(key.GetScalar()) + ", expected " +
               Quote(firstKey) + " or " + Quote(secondKey));
    }
  }
}
} // namespace

class zorynth::DataSourcesAsset::ValueDeclaration final
    : public DynamicDataSourceDeclaration {
public:
  ValueDeclaration(std::string_view name, const DataSourceValueType &type,
                   YamlNode description, AssetManager &assets)
      : DynamicDataSourceDeclaration(name, type.GetValueType()), m_type(type),
        m_description(description), m_assets(assets) {}

  std::unique_ptr<DataSourceBase>
  CreateSource(DataSourceRegistry &) const override {
    YamlFieldReader reader(m_description, m_assets);
    return m_type.CreateValue(reader, ValueKey);
  }

  bool IsPersistent() const override { return true; }
  bool IsWritable() const override { return true; }

private:
  const DataSourceValueType &m_type;
  YamlNode m_description;
  AssetManager &m_assets;
};

zorynth::DataSourcesAsset::DataSourcesAsset(AssetKey<DataSourcesAsset> key)
    : Asset(key) {}

zorynth::DataSourcesAsset::~DataSourcesAsset() = default;

bool zorynth::DataSourcesAsset::Load(std::string_view path,
                                     AssetManager &assets) {
  std::error_code error;
  if (!std::filesystem::is_regular_file(path, error)) {
    return false;
  }
  m_document.Load(path);
  const YamlNode root = m_document.GetRoot();
  if (!root.IsValid()) {
    return true;
  }
  if (!root.IsMapping()) {
    root.Fail("expected a mapping of data source names");
  }
  const int count = root.GetCount();
  for (int index = 0; index < count; index++) {
    AddSource(root.GetKey(index), root.GetValue(index), assets);
  }
  return true;
}

void zorynth::DataSourcesAsset::AddSource(YamlNode name, YamlNode description,
                                          AssetManager &assets) {
  if (!DataSourceDeclaration::IsValidName(name.GetScalar())) {
    name.Fail("data source name must be lowercase letters, digits, '_' "
              "or '.'");
  }
  if (DataSourceDeclaration::Find(name.GetScalar()) != nullptr) {
    name.Fail("data source " + Quote(name.GetScalar()) +
              " is already declared");
  }
  CheckCapacity(name);
  if (!description.IsMapping()) {
    description.Fail("expected a mapping describing the data source");
  }
  if (description.Find(FilterKey).IsValid()) {
    AddFilteredSource(name, description);
  } else if (description.Find(TypeKey).IsValid()) {
    AddValueSource(name, description, assets);
  } else {
    description.Fail("expected a " + Quote(TypeKey) + " or a " +
                     Quote(FilterKey) + " key");
  }
}

void zorynth::DataSourcesAsset::AddValueSource(YamlNode name,
                                               YamlNode description,
                                               AssetManager &assets) {
  CheckKeys(description, TypeKey, ValueKey);
  const YamlNode typeName = description.Find(TypeKey);
  const DataSourceValueType *type =
      DataSourceValueType::Find(typeName.GetScalar());
  if (type == nullptr) {
    typeName.Fail("unknown data source value type " +
                  Quote(typeName.GetScalar()));
  }
  YamlFieldReader reader(description, assets);
  reader.Skip(TypeKey);
  const std::unique_ptr<DataSourceBase> checkedValue =
      type->CreateValue(reader, ValueKey);
  reader.CheckAllFieldsRead();
  m_values[m_valueCount] = std::make_unique<ValueDeclaration>(
      name.GetScalar(), *type, description, assets);
  m_valueCount++;
}

void zorynth::DataSourcesAsset::AddFilteredSource(YamlNode name,
                                                  YamlNode description) {
  CheckKeys(description, FilterKey, ParamsKey);
  const YamlNode filterName = description.Find(FilterKey);
  const DataSourceFilter *filter =
      DataSourceFilter::Find(filterName.GetScalar());
  if (filter == nullptr) {
    filterName.Fail("unknown filter " + Quote(filterName.GetScalar()));
  }
  const YamlNode params = description.Find(ParamsKey);
  if (!params.IsValid() || !params.IsSequence()) {
    description.Fail("expected a " + Quote(ParamsKey) +
                     " sequence of data source names");
  }
  const int paramCount = params.GetCount();
  if (paramCount > DataSourceFilter::MaxParams) {
    params.Fail("too many params");
  }
  std::string_view paramNames[DataSourceFilter::MaxParams];
  for (int index = 0; index < paramCount; index++) {
    paramNames[index] = params.GetItem(index).GetScalar();
  }
  const std::string error =
      FilteredDataSourceDeclaration::FindError(*filter, paramNames, paramCount);
  if (!error.empty()) {
    params.Fail(error);
  }
  m_filtered[m_filteredCount] = std::make_unique<FilteredDataSourceDeclaration>(
      name.GetScalar(), *filter, paramNames, paramCount);
  m_filteredCount++;
}

void zorynth::DataSourcesAsset::CheckCapacity(YamlNode name) const {
  if (GetSourceCount() >= MaxSources) {
    name.Fail("too many data sources in one file (max " +
              std::to_string(MaxSources) + ")");
  }
}
