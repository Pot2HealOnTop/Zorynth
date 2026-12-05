#ifndef __DATA_SOURCE_KEY
#define __DATA_SOURCE_KEY

#include "core/Hash.h"
#include <cstdint>
#include <string_view>

namespace zorynth {
template <typename T> class DataSourceKey {
public:
  consteval explicit DataSourceKey(std::string_view name)
      : m_value(HashFnv1a(name)), m_name(name) {
    if (name.empty()) {
      throw "DataSourceKey: name is empty";
    }
  }

  constexpr std::uint64_t GetValue() const { return m_value; }
  constexpr std::string_view GetName() const { return m_name; }

private:
  std::uint64_t m_value = 0;
  std::string_view m_name;
};
} // namespace zorynth

#endif // __DATA_SOURCE_KEY
