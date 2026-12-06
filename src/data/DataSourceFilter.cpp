#include "data/DataSourceFilter.h"
#include "core/Fatal.h"
#include <string>

namespace {
constexpr int MaxFilters = 64;

struct FilterTable {
  const zorynth::DataSourceFilter *Filters[MaxFilters]{};
  int Count = 0;
};

FilterTable &GetTable() {
  static FilterTable table;
  return table;
}
} // namespace

zorynth::DataSourceFilter::DataSourceFilter(std::string_view name,
                                            DataSourceTypeId resultType,
                                            const DataSourceTypeId *paramTypes,
                                            int paramCount)
    : m_name(name), m_resultType(resultType), m_paramCount(paramCount) {
  if (paramCount < 1 || paramCount > MaxParams) {
    Fatal("DataSourceFilter: filter '" + std::string(name) +
          "' has an invalid param count");
  }
  for (int index = 0; index < paramCount; index++) {
    m_paramTypes[index] = paramTypes[index];
  }
  if (Find(name) != nullptr) {
    Fatal("DataSourceFilter: filter '" + std::string(name) +
          "' is registered twice");
  }
  FilterTable &table = GetTable();
  if (table.Count >= MaxFilters) {
    Fatal("DataSourceFilter: too many filters, cannot add '" +
          std::string(name) + "'");
  }
  table.Filters[table.Count] = this;
  table.Count++;
}

zorynth::DataSourceTypeId
zorynth::DataSourceFilter::GetParamType(int index) const {
  if (index < 0 || index >= m_paramCount) {
    Fatal("DataSourceFilter::GetParamType: index out of range");
  }
  return m_paramTypes[index];
}

void zorynth::DataSourceFilter::CheckParams(DataSourceBase *const *params,
                                            int paramCount) const {
  if (paramCount != m_paramCount) {
    Fatal("DataSourceFilter::CreateSource: filter '" + std::string(m_name) +
          "' expects " + std::to_string(m_paramCount) + " params, got " +
          std::to_string(paramCount));
  }
  for (int index = 0; index < paramCount; index++) {
    if (params[index] == nullptr) {
      Fatal("DataSourceFilter::CreateSource: filter '" + std::string(m_name) +
            "' got a null param");
    }
    if (params[index]->GetValueType() != m_paramTypes[index]) {
      Fatal("DataSourceFilter::CreateSource: filter '" + std::string(m_name) +
            "' got a param of another value type at index " +
            std::to_string(index));
    }
  }
}

void zorynth::DataSourceFilter::CheckParams(const DataSourceAccess *params,
                                            int paramCount) const {
  DataSourceBase *sources[MaxParams]{};
  for (int index = 0; index < paramCount && index < MaxParams; index++) {
    sources[index] = &params[index].GetSource();
  }
  CheckParams(sources, paramCount);
}

const zorynth::DataSourceFilter *
zorynth::DataSourceFilter::Find(std::string_view name) {
  const FilterTable &table = GetTable();
  for (int index = 0; index < table.Count; index++) {
    if (table.Filters[index]->GetName() == name) {
      return table.Filters[index];
    }
  }
  return nullptr;
}

int zorynth::DataSourceFilter::GetCount() { return GetTable().Count; }

const zorynth::DataSourceFilter &zorynth::DataSourceFilter::Get(int index) {
  if (index < 0 || index >= GetCount()) {
    Fatal("DataSourceFilter::Get: index out of range");
  }
  return *GetTable().Filters[index];
}
