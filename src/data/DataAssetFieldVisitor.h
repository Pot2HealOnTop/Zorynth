#ifndef __DATA_ASSET_FIELD_VISITOR
#define __DATA_ASSET_FIELD_VISITOR

#include "assets/AssetHandle.h"
#include "assets/AssetManager.h"
#include "core/FieldVisitor.h"
#include "data/DataSourceBase.h"
#include <cstdint>
#include <string>
#include <string_view>
#include <type_traits>

namespace zorynth {
class DataAssetFieldVisitor : public FieldVisitor {
public:
  explicit DataAssetFieldVisitor(std::string_view fieldName)
      : m_fieldName(fieldName) {}

  void Field(std::string_view name, bool &value) override;
  void Field(std::string_view name, int &value) override;
  void Field(std::string_view name, float &value) override;
  void Field(std::string_view name, sf::Vector2f &value) override;
  void Field(std::string_view name, sf::Vector2i &value) override;
  void Field(std::string_view name, sf::Angle &value) override;
  void Field(std::string_view name, sf::Time &value) override;
  void Field(std::string_view name, sf::Color &value) override;
  void Field(std::string_view name, sf::IntRect &value) override;
  void Field(std::string_view name, std::string &value) override;
  void Field(std::string_view name, UICommandList &value) override;
  void Field(std::string_view name,
             std::unique_ptr<UICommandList> &value) override;
  void Field(std::string_view name, GlobalCommandList &value) override;

protected:
  virtual void OnField(DataSourceTypeId valueType, const void *value) = 0;
  virtual void OnAssetField(std::uint64_t key, AssetTypeId assetType) = 0;

  BindingFieldKind BindingField(std::string_view name, std::string &sourceName,
                                std::string &fieldName, std::string &filterName,
                                DataSourceTypeId valueType) override;
  FieldVisitor *BeginObject(std::string_view name, int &typeIndex,
                            const std::string_view *typeNames,
                            int typeCount) override;
  void EndObject() override {}
  bool BeginObjectList(std::string_view, int &, int) override { return false; }
  FieldVisitor &BeginListItem(int) override { return *this; }
  void EnumListField(std::string_view name, bool *isSet,
                     const std::string_view *names, int count) override;
  void TimeListField(std::string_view name, sf::Time *values,
                     int capacity) override;
  bool ComponentField(std::string_view name,
                      bool (*isInstance)(const Component &component),
                      Handle<Component> &component) override;
  void AssetField(std::string_view name, std::uint64_t &key,
                  AssetTypeId type) override;
  AssetManager &GetAssets() override;
  void EnumField(std::string_view name, int &index,
                 const std::string_view *names, int count) override;

private:
  template <typename T> void VisitField(std::string_view name, const T &value) {
    if (name == m_fieldName) {
      OnField(GetDataSourceTypeId<T>(), &value);
    }
  }

  std::string_view m_fieldName;
};

class DataAssetFieldTypeFinder final : public DataAssetFieldVisitor {
public:
  using DataAssetFieldVisitor::DataAssetFieldVisitor;

  DataSourceTypeId GetValueType() const { return m_valueType; }

private:
  void OnField(DataSourceTypeId valueType, const void *value) override;
  void OnAssetField(std::uint64_t key, AssetTypeId assetType) override;

  DataSourceTypeId m_valueType = nullptr;
};

template <typename T>
class DataAssetFieldCopier final : public DataAssetFieldVisitor {
public:
  DataAssetFieldCopier(std::string_view fieldName, T &target,
                       AssetManager &assets)
      : DataAssetFieldVisitor(fieldName), m_target(target), m_assets(assets) {}

private:
  using Asset = typename HandledAsset<T>::Type;

  void OnField(DataSourceTypeId valueType, const void *value) override {
    if (valueType == GetDataSourceTypeId<T>()) {
      m_target = *static_cast<const T *>(value);
    }
  }

  void OnAssetField(std::uint64_t key, AssetTypeId assetType) override {
    if constexpr (!std::is_void_v<Asset>) {
      if (assetType == GetAssetTypeId<Asset>()) {
        m_target = MakeSoftAsset<Asset>(key).Load(m_assets);
      }
    }
  }

  T &m_target;
  AssetManager &m_assets;
};
} // namespace zorynth

#endif // __DATA_ASSET_FIELD_VISITOR
