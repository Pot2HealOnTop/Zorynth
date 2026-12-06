#include "data/DataSourceValueType.h"
#include "core/Fatal.h"
#include <string>

namespace {
constexpr int MaxValueTypes = 32;

struct ValueTypeTable {
  const zorynth::DataSourceValueType *ValueTypes[MaxValueTypes]{};
  int Count = 0;
};

ValueTypeTable &GetTable() {
  static ValueTypeTable table;
  return table;
}
} // namespace

zorynth::DataSourceValueType::DataSourceValueType(std::string_view name,
                                                  DataSourceTypeId valueType,
                                                  AssetTypeId assetType)
    : m_name(name), m_valueType(valueType), m_assetType(assetType) {
  if (Find(name) != nullptr) {
    Fatal("DataSourceValueType: type '" + std::string(name) +
          "' is registered twice");
  }
  if (FindByValueType(valueType) != nullptr) {
    Fatal("DataSourceValueType: type '" + std::string(name) +
          "' registers a value type that already has a name");
  }
  ValueTypeTable &table = GetTable();
  if (table.Count >= MaxValueTypes) {
    Fatal("DataSourceValueType: too many value types, cannot add '" +
          std::string(name) + "'");
  }
  table.ValueTypes[table.Count] = this;
  table.Count++;
}

const zorynth::DataSourceValueType *
zorynth::DataSourceValueType::Find(std::string_view name) {
  const ValueTypeTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.ValueTypes[index]->GetName() == name) {
      return table.ValueTypes[index];
    }
  }
  return nullptr;
}

const zorynth::DataSourceValueType *
zorynth::DataSourceValueType::FindByValueType(DataSourceTypeId valueType) {
  const ValueTypeTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.ValueTypes[index]->GetValueType() == valueType) {
      return table.ValueTypes[index];
    }
  }
  return nullptr;
}

const zorynth::DataSourceValueType *
zorynth::DataSourceValueType::FindByAssetType(AssetTypeId assetType) {
  const ValueTypeTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (assetType != nullptr &&
        table.ValueTypes[index]->GetAssetType() == assetType) {
      return table.ValueTypes[index];
    }
  }
  return nullptr;
}

zorynth::DataSourceTypeId
zorynth::DataSourceValueType::FindAssetFieldType(DataSourceTypeId sourceType,
                                                 std::string_view field) {
  const DataSourceValueType *assetType = FindByValueType(sourceType);
  if (assetType == nullptr) {
    return nullptr;
  }
  const DataSourceTypeId fieldType = assetType->FindFieldType(field);
  return FindByValueType(fieldType) != nullptr ? fieldType : nullptr;
}

std::unique_ptr<zorynth::DataSourceBase>
zorynth::DataSourceValueType::CreateAssetFieldSource(
    DataSourceBase &assetSource, std::string_view field, AssetManager &assets) {
  const DataSourceValueType *assetType =
      FindByValueType(assetSource.GetValueType());
  if (assetType == nullptr) {
    Fatal("DataSourceValueType::CreateAssetFieldSource: data source holds no "
          "data asset");
  }
  const DataSourceValueType *fieldValueType =
      FindByValueType(FindAssetFieldType(assetType->GetValueType(), field));
  if (fieldValueType == nullptr) {
    Fatal("DataSourceValueType::CreateAssetFieldSource: no field '" +
          std::string(field) + "' of a known value type");
  }
  return fieldValueType->CreateFieldSource(assetSource, *assetType, field,
                                           assets);
}

void zorynth::DescribeDataAsset(const DataSourceValueType &assetType,
                                const DataSourceBase &assetSource,
                                FieldVisitor &visitor) {
  assetType.DescribeDataAsset(assetSource, visitor);
}

int zorynth::DataSourceValueType::GetCount() { return GetTable().Count; }

const zorynth::DataSourceValueType &
zorynth::DataSourceValueType::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("DataSourceValueType::Get: index out of range");
  }
  return *GetTable().ValueTypes[index];
}
