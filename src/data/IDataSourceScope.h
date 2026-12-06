#ifndef __I_DATA_SOURCE_SCOPE
#define __I_DATA_SOURCE_SCOPE

#include "data/DataSourceBase.h"
#include <string_view>

namespace zorynth {
class IDataSourceScope {
public:
  virtual ~IDataSourceScope() = default;

  virtual DataSourceTypeId FindLocalType(std::string_view name) const = 0;
  virtual DataSourceBase *FindLocalSource(std::string_view name) const = 0;
};
} // namespace zorynth

#endif // __I_DATA_SOURCE_SCOPE
