#ifndef __FATAL
#define __FATAL

#include "core/ZObject.h"
#include <source_location>
#include <string_view>
#include <typeinfo>

namespace zorynth {
[[noreturn]] void
Fatal(std::string_view message,
      const std::source_location &location = std::source_location::current());

[[noreturn]] void FatalInvalidHandle(const std::type_info &type, ZObjectId id,
                                     const std::source_location &location);
} // namespace zorynth

#endif // __FATAL
