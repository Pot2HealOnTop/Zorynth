#ifndef __DYNAMIC_DATA_SOURCE_DECLARATION
#define __DYNAMIC_DATA_SOURCE_DECLARATION

#include "data/DataSourceBase.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"
#include <memory>
#include <string>
#include <string_view>

namespace zorynth {
class DataSourceRegistry;

class DynamicDataSourceDeclaration : public DataSourceDeclaration {
public:
  DataSourceBase &FindOrCreate(DataSourceRegistry &registry) const final;

  virtual std::unique_ptr<DataSourceBase>
  CreateSource(DataSourceRegistry &registry) const = 0;
  virtual bool IsPersistent() const { return false; }

protected:
  DynamicDataSourceDeclaration(std::string_view name,
                               DataSourceTypeId valueType)
      : DataSourceDeclaration(name, valueType) {}
  ~DynamicDataSourceDeclaration() = default;
};

class FilteredDataSourceDeclaration final
    : public DynamicDataSourceDeclaration {
public:
  FilteredDataSourceDeclaration(std::string_view name,
                                const DataSourceFilter &filter,
                                const std::string_view *paramNames,
                                int paramCount);

  std::unique_ptr<DataSourceBase>
  CreateSource(DataSourceRegistry &registry) const override;
  bool IsWritable() const override { return false; }

  static std::string FindError(const DataSourceFilter &filter,
                               const std::string_view *paramNames,
                               int paramCount);

private:
  const DataSourceFilter &m_filter;
  std::string m_paramNames[DataSourceFilter::MaxParams];
  int m_paramCount = 0;
};
} // namespace zorynth

#endif // __DYNAMIC_DATA_SOURCE_DECLARATION
