#ifndef __FATAL
#define __FATAL

#include "core/ZObject.h"
#include <source_location>
#include <string_view>
#include <typeinfo>

namespace zorynth {
class FatalContext {
public:
  static constexpr int MaxContexts = 16;

  FatalContext(const FatalContext &) = delete;
  FatalContext &operator=(const FatalContext &) = delete;

  virtual void PrintContext() const = 0;

protected:
  FatalContext();
  ~FatalContext();
};

class FatalListener {
public:
  static constexpr int MaxListeners = 8;

  FatalListener(const FatalListener &) = delete;
  FatalListener &operator=(const FatalListener &) = delete;

  virtual void OnFatal() = 0;

protected:
  FatalListener();
  ~FatalListener();
};

[[noreturn]] void
Fatal(std::string_view message,
      const std::source_location &location = std::source_location::current());

[[noreturn]] void FatalInvalidHandle(const std::type_info &type, ZObjectId id,
                                     const std::source_location &location);
} // namespace zorynth

#endif // __FATAL
