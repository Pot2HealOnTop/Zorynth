#include "data/BindableValue.h"
#include "data/DataSourceDeclaration.h"

std::string zorynth::FindBindingError(std::string_view sourceName,
                                      std::string_view filterName,
                                      DataSourceTypeId valueType) {
  const std::string source(sourceName);
  const DataSourceDeclaration *declaration =
      DataSourceDeclaration::Find(sourceName);
  if (declaration == nullptr) {
    return "unknown data source '" + source + "'";
  }
  if (filterName.empty()) {
    if (declaration->GetValueType() != valueType) {
      return "data source '" + source +
             "' holds another value type than this field";
    }
    return {};
  }
  const std::string filterText(filterName);
  const DataSourceFilter *filter = DataSourceFilter::Find(filterName);
  if (filter == nullptr) {
    return "unknown filter '" + filterText + "'";
  }
  if (filter->GetResultType() != valueType) {
    return "filter '" + filterText +
           "' gives another value type than this field";
  }
  if (filter->GetParamCount() != 1) {
    return "filter '" + filterText + "' takes " +
           std::to_string(filter->GetParamCount()) +
           " params, a binding gives only one";
  }
  if (filter->GetParamType(0) != declaration->GetValueType()) {
    return "filter '" + filterText + "' does not take the value type of '" +
           source + "'";
  }
  return {};
}
