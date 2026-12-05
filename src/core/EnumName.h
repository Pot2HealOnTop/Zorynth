#ifndef __ENUM_NAME
#define __ENUM_NAME

#include <string_view>

namespace zorynth {
template <typename E> struct EnumName {
  std::string_view Name;
  E Value;
};
} // namespace zorynth

#endif // __ENUM_NAME
