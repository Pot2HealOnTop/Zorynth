#ifndef __PHYSICS_ERROR
#define __PHYSICS_ERROR

namespace zorynth::physics {
using ErrorHandler = void (*)(const char *message);

void SetErrorHandler(ErrorHandler handler);
[[noreturn]] void ReportError(const char *message);
} // namespace zorynth::physics

#endif // __PHYSICS_ERROR
