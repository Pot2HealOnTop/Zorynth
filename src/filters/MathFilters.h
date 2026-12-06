#ifndef __MATH_FILTERS
#define __MATH_FILTERS

namespace zorynth {
inline float ComputeRatio(const float &value, const float &maximum) {
  return maximum > 0.f ? value / maximum : 0.f;
}
} // namespace zorynth

#endif // __MATH_FILTERS
