#ifndef __MATH_FILTERS
#define __MATH_FILTERS

namespace zorynth {
inline constexpr float LowHealthRatio = 0.3f;

float ComputeRatio(const float &value, const float &maximum);
bool IsLowHealth(const float &health, const float &maxHealth);
} // namespace zorynth

#endif // __MATH_FILTERS
