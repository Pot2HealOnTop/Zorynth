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
                                                  DataSourceTypeId valueType)
    : m_name(name), m_valueType(valueType) {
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

int zorynth::DataSourceValueType::GetCount() { return GetTable().Count; }

const zorynth::DataSourceValueType &
zorynth::DataSourceValueType::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("DataSourceValueType::Get: index out of range");
  }
  return *GetTable().ValueTypes[index];
}
