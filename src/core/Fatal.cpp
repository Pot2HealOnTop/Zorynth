#include "core/Fatal.h"
#include <cstdio>
#include <cstdlib>
#ifndef _MSC_VER
#include <cxxabi.h>
#include <memory>
#endif

namespace {
#ifndef _MSC_VER
struct FreeDeleter {
  void operator()(char *pointer) const { std::free(pointer); }
};
#endif

void PrintLocation(const std::source_location &location) {
  std::fprintf(stderr, "  at %s:%u\n  in %s\n", location.file_name(),
               static_cast<unsigned>(location.line()),
               location.function_name());
}

[[noreturn]] void Abort() {
  std::fflush(stderr);
  std::abort();
}
} // namespace

void zorynth::Fatal(std::string_view message,
                    const std::source_location &location) {
  std::fprintf(stderr, "[zorynth] FATAL: %.*s\n",
               static_cast<int>(message.size()), message.data());
  PrintLocation(location);
  Abort();
}

void zorynth::FatalInvalidHandle(const std::type_info &type, ZObjectId id,
                                 const std::source_location &location) {
#ifdef _MSC_VER
  // Avec MSVC, name() renvoie déjà un nom lisible.
  const char *typeName = type.name();
#else
  int status = 0;
  const std::unique_ptr<char, FreeDeleter> demangled(
      abi::__cxa_demangle(type.name(), nullptr, nullptr, &status));
  const char *typeName = status == 0 ? demangled.get() : type.name();
#endif

  if (id.Index == ZObjectId::InvalidIndex) {
    std::fprintf(stderr,
                 "[zorynth] FATAL: Get() on empty Handle<%s> (never assigned "
                 "or reset)\n",
                 typeName);
  } else {
    std::fprintf(stderr,
                 "[zorynth] FATAL: Get() on dead Handle<%s> (index %u, "
                 "generation %u): object was destroyed\n",
                 typeName, id.Index, id.Generation);
  }
  PrintLocation(location);
  Abort();
}
