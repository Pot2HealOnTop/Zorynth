#ifndef __DATA_SOURCE_VALUE_TYPE
#define __DATA_SOURCE_VALUE_TYPE

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "assets/DataAsset.h"
#include "core/FieldVisitor.h"
#include "data/AssetFieldDataSource.h"
#include "data/DataAssetFieldVisitor.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/ValueDataSource.h"
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>

namespace zorynth {
class DataSourceValueType {
public:
  DataSourceValueType(const DataSourceValueType &) = delete;
  DataSourceValueType &operator=(const DataSourceValueType &) = delete;
  DataSourceValueType(DataSourceValueType &&) = delete;
  DataSourceValueType &operator=(DataSourceValueType &&) = delete;

  std::string_view GetName() const { return m_name; }
  DataSourceTypeId GetValueType() const { return m_valueType; }
  AssetTypeId GetAssetType() const { return m_assetType; }

  virtual std::unique_ptr<DataSourceBase>
  CreateValue(FieldVisitor &visitor, std::string_view field) const = 0;
  virtual DataSourceTypeId FindFieldType(std::string_view field) const = 0;
  virtual void DescribeDataAsset(const DataSourceBase &source,
                                 FieldVisitor &visitor) const = 0;
  virtual std::unique_ptr<DataSourceBase>
  CreateFieldSource(DataSourceBase &assetSource,
                    const DataSourceValueType &assetType,
                    std::string_view field, AssetManager &assets) const = 0;

  static const DataSourceValueType *Find(std::string_view name);
  static const DataSourceValueType *FindByValueType(DataSourceTypeId valueType);
  static const DataSourceValueType *FindByAssetType(AssetTypeId assetType);
  static DataSourceTypeId FindAssetFieldType(DataSourceTypeId sourceType,
                                             std::string_view field);
  static std::unique_ptr<DataSourceBase>
  CreateAssetFieldSource(DataSourceBase &assetSource, std::string_view field,
                         AssetManager &assets);
  static int GetCount();
  static const DataSourceValueType &Get(int index);

protected:
  DataSourceValueType(std::string_view name, DataSourceTypeId valueType,
                      AssetTypeId assetType);
  ~DataSourceValueType() = default;

private:
  std::string_view m_name;
  DataSourceTypeId m_valueType = nullptr;
  AssetTypeId m_assetType = nullptr;
};

template <typename T>
class DataSourceValueTypeRegistration final : public DataSourceValueType {
public:
  explicit DataSourceValueTypeRegistration(std::string_view name)
      : DataSourceValueType(name, GetDataSourceTypeId<T>(), GetHandledType()) {}

  std::unique_ptr<DataSourceBase>
  CreateValue(FieldVisitor &visitor, std::string_view field) const override {
    T value{};
    visitor.Field(field, value);
    return std::make_unique<ValueDataSource<T>>(value);
  }

  DataSourceTypeId FindFieldType(std::string_view field) const override {
    if constexpr (std::is_void_v<Data>) {
      return nullptr;
    } else {
      Data value{};
      DataAssetFieldTypeFinder finder(field);
      value.Describe(finder);
      return finder.GetValueType();
    }
  }

  void DescribeDataAsset(const DataSourceBase &source,
                         FieldVisitor &visitor) const override {
    if constexpr (!std::is_void_v<Data>) {
      const T &asset = static_cast<const DataSource<T> &>(source).GetValue();
      if (asset.IsValid()) {
        Data value = asset->GetValue();
        value.Describe(visitor);
      }
    }
  }

  std::unique_ptr<DataSourceBase> CreateFieldSource(
      DataSourceBase &assetSource, const DataSourceValueType &assetType,
      std::string_view field, AssetManager &assets) const override {
    return std::make_unique<AssetFieldDataSource<T>>(assetSource, assetType,
                                                     field, assets);
  }

private:
  using Asset = typename HandledAsset<T>::Type;
  using Data = typename DataAssetValue<Asset>::Type;

  static constexpr AssetTypeId GetHandledType() {
    if constexpr (std::is_void_v<Asset>) {
      return nullptr;
    } else {
      return GetAssetTypeId<Asset>();
    }
  }
};
} // namespace zorynth

#define REGISTER_DATA_SOURCE_VALUE_TYPE(name, ...)                             \
  const zorynth::DataSourceValueTypeRegistration<__VA_ARGS__>                  \
      name##ValueTypeRegistration(#name)

#endif // __DATA_SOURCE_VALUE_TYPE
