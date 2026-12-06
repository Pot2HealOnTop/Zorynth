#ifndef __ASSET_FIELD_DATA_SOURCE
#define __ASSET_FIELD_DATA_SOURCE

#include "data/DataAssetFieldVisitor.h"
#include "data/DataSource.h"
#include "data/DataSourceBase.h"
#include "data/IDataSourceListener.h"
#include <string>
#include <string_view>

namespace zorynth {
class AssetManager;
class DataSourceValueType;

void DescribeDataAsset(const DataSourceValueType &assetType,
                       const DataSourceBase &assetSource,
                       FieldVisitor &visitor);

template <typename T>
class AssetFieldDataSource final : public DataSource<T>,
                                   private IDataSourceListener {
public:
  AssetFieldDataSource(DataSourceBase &assetSource,
                       const DataSourceValueType &assetType,
                       std::string_view fieldName, AssetManager &assets)
      : m_assetSource(assetSource), m_assetType(assetType),
        m_fieldName(fieldName), m_assets(assets) {
    m_assetSource.Subscribe(*this);
    m_value = ReadField();
  }

  ~AssetFieldDataSource() override { m_assetSource.Unsubscribe(*this); }

  const T &GetValue() const override { return m_value; }

private:
  T ReadField() const {
    T value{};
    DataAssetFieldCopier<T> copier(m_fieldName, value, m_assets);
    DescribeDataAsset(m_assetType, m_assetSource, copier);
    return value;
  }

  void OnDataSourceChanged(const DataSourceBase &) override {
    T value = ReadField();
    if (value == m_value) {
      return;
    }
    m_value = value;
    this->Notify();
  }

  DataSourceBase &m_assetSource;
  const DataSourceValueType &m_assetType;
  std::string m_fieldName;
  AssetManager &m_assets;
  T m_value{};
};
} // namespace zorynth

#endif // __ASSET_FIELD_DATA_SOURCE
