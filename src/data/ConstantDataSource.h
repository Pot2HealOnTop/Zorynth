#ifndef __CONSTANT_DATA_SOURCE
#define __CONSTANT_DATA_SOURCE

#include "data/DataSource.h"

namespace zorynth {
template <typename T> class ConstantDataSource final : public DataSource<T> {
public:
  explicit ConstantDataSource(const T &value) : m_value(value) {}

  const T &GetValue() const override { return m_value; }

private:
  const T m_value;
};
} // namespace zorynth

#endif // __CONSTANT_DATA_SOURCE
