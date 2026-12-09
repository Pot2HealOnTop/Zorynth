#ifndef __IDATA_SOURCE_SCOPE
#define __IDATA_SOURCE_SCOPE

#include "data/DataSourceBase.h"
#include <string_view>

namespace zorynth {
class IDataSourceScope {
public:
  virtual ~IDataSourceScope() = default;

  virtual DataSourceTypeId FindLocalType(std::string_view name) const = 0;
  virtual DataSourceBase *FindLocalSource(std::string_view name) const = 0;
  virtual bool IsLocalWritable(std::string_view name) const = 0;
  virtual bool IsEditTime() const = 0;
};
} // namespace zorynth

#endif // __IDATA_SOURCE_SCOPE
