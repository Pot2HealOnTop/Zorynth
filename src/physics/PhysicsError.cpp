#include "physics/PhysicsError.h"
#include <cstdio>
#include <cstdlib>

namespace {
void PrintAndAbort(const char *message) {
  std::fprintf(stderr, "[physics] %s\n", message);
  std::abort();
}

zorynth::physics::ErrorHandler s_errorHandler = PrintAndAbort;
} // namespace

void zorynth::physics::SetErrorHandler(ErrorHandler handler) {
  s_errorHandler = handler != nullptr ? handler : PrintAndAbort;
}

void zorynth::physics::ReportError(const char *message) {
  s_errorHandler(message);
  // Le handler ne doit pas rendre la main : une erreur physique est fatale.
  std::abort();
}
