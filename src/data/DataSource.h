#ifndef __DATA_SOURCE
#define __DATA_SOURCE

#include "data/DataSourceBase.h"

namespace zorynth {
template <typename T> class DataSource : public DataSourceBase {
public:
  virtual const T &GetValue() const = 0;

protected:
  DataSource() : DataSourceBase(GetDataSourceTypeId<T>()) {}
};
} // namespace zorynth

#endif // __DATA_SOURCE
