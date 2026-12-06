#include "data/BindableValue.h"
#include "core/Fatal.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceValueType.h"
#include "data/IDataSourceScope.h"

zorynth::DataSourceBase *
zorynth::FindScopedSource(const IDataSourceScope *scope,
                          std::string_view sourceName) {
  if (scope == nullptr || scope->FindLocalType(sourceName) == nullptr) {
    return nullptr;
  }
  DataSourceBase *source = scope->FindLocalSource(sourceName);
  if (source == nullptr) {
    Fatal("FindScopedSource: local data source '" + std::string(sourceName) +
          "' is not created yet");
  }
  return source;
}

std::string zorynth::FindWritableSourceError(std::string_view sourceName,
                                             DataSourceTypeId valueType,
                                             const IDataSourceScope *scope) {
  const std::string source(sourceName);
  DataSourceTypeId sourceType = nullptr;
  bool isWritable = false;
  if (scope != nullptr && scope->FindLocalType(sourceName) != nullptr) {
    sourceType = scope->FindLocalType(sourceName);
    isWritable = scope->IsLocalWritable(sourceName);
  } else {
    const DataSourceDeclaration *declaration =
        DataSourceDeclaration::Find(sourceName);
    if (declaration == nullptr) {
      return "unknown data source '" + source + "'";
    }
    sourceType = declaration->GetValueType();
    isWritable = declaration->IsWritable();
  }
  if (sourceType != valueType) {
    return "data source '" + source + "' holds another value type";
  }
  if (!isWritable) {
    return "data source '" + source +
           "' is computed by a filter, it cannot be written";
  }
  return {};
}

std::string zorynth::FindBindingError(std::string_view sourceName,
                                      std::string_view fieldName,
                                      std::string_view filterName,
                                      DataSourceTypeId valueType,
                                      const IDataSourceScope *scope) {
  std::string source(sourceName);
  DataSourceTypeId sourceType =
      scope != nullptr ? scope->FindLocalType(sourceName) : nullptr;
  if (sourceType == nullptr) {
    const DataSourceDeclaration *declaration =
        DataSourceDeclaration::Find(sourceName);
    if (declaration == nullptr) {
      return "unknown data source '" + source + "'";
    }
    sourceType = declaration->GetValueType();
  }
  if (!fieldName.empty()) {
    const std::string field(fieldName);
    sourceType = DataSourceValueType::FindAssetFieldType(sourceType, fieldName);
    if (sourceType == nullptr) {
      return "data source '" + source + "' has no field '" + field +
             "' of a known value type";
    }
    source += "." + field;
  }
  if (filterName.empty()) {
    if (sourceType != valueType) {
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
  if (filter->GetParamType(0) != sourceType) {
    return "filter '" + filterText + "' does not take the value type of '" +
           source + "'";
  }
  return {};
}
