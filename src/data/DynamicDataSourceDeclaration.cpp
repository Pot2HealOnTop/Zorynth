#include "data/DynamicDataSourceDeclaration.h"
#include "core/Fatal.h"
#include "data/DataSourceHandle.h"
#include "data/DataSourceRegistry.h"

zorynth::DataSourceBase &zorynth::DynamicDataSourceDeclaration::FindOrCreate(
    DataSourceRegistry &registry) const {
  return registry.FindOrAdd(*this);
}

zorynth::FilteredDataSourceDeclaration::FilteredDataSourceDeclaration(
    std::string_view name, const DataSourceFilter &filter,
    const std::string_view *paramNames, int paramCount)
    : DynamicDataSourceDeclaration(name, filter.GetResultType()),
      m_filter(filter), m_paramCount(paramCount) {
  if (paramCount != filter.GetParamCount()) {
    Fatal("FilteredDataSourceDeclaration: source '" + std::string(name) +
          "' gives " + std::to_string(paramCount) + " params to filter '" +
          std::string(filter.GetName()) + "', which takes " +
          std::to_string(filter.GetParamCount()));
  }
  for (int index = 0; index < paramCount; index++) {
    m_paramNames[index] = paramNames[index];
  }
}

std::unique_ptr<zorynth::DataSourceBase>
zorynth::FilteredDataSourceDeclaration::CreateSource(
    DataSourceRegistry &registry) const {
  DataSourceAccess params[DataSourceFilter::MaxParams];
  for (int index = 0; index < m_paramCount; index++) {
    params[index] = registry.AcquireDeclared(m_paramNames[index]);
  }
  return m_filter.CreateSource(params, m_paramCount);
}

std::string zorynth::FilteredDataSourceDeclaration::FindError(
    const DataSourceFilter &filter, const std::string_view *paramNames,
    int paramCount) {
  const std::string filterName(filter.GetName());
  if (paramCount != filter.GetParamCount()) {
    return "filter '" + filterName + "' takes " +
           std::to_string(filter.GetParamCount()) + " params, got " +
           std::to_string(paramCount);
  }
  for (int index = 0; index < paramCount; index++) {
    const std::string paramName(paramNames[index]);
    const DataSourceDeclaration *param =
        DataSourceDeclaration::Find(paramNames[index]);
    if (param == nullptr) {
      return "unknown data source '" + paramName + "'";
    }
    if (param->GetValueType() != filter.GetParamType(index)) {
      return "filter '" + filterName + "' does not take the value type of '" +
             paramName + "' as param " + std::to_string(index + 1);
    }
  }
  return {};
}
