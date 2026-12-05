#ifndef __VALUE_DATA_SOURCE
#define __VALUE_DATA_SOURCE

#include "data/DataSource.h"

namespace zorynth {
template <typename T> class ValueDataSource final : public DataSource<T> {
public:
  ValueDataSource() = default;
  explicit ValueDataSource(const T &value) : m_value(value) {}

  const T &GetValue() const override { return m_value; }

  void Set(const T &value) {
    if (m_value == value) {
      return;
    }
    m_value = value;
    this->Notify();
  }

private:
  T m_value{};
};
} // namespace zorynth

#endif // __VALUE_DATA_SOURCE
