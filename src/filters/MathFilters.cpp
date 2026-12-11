#include "filters/MathFilters.h"
#include "data/DataSourceFilter.h"

namespace zorynth {
DATA_SOURCE_FILTER("ratio", ComputeRatio, float, const float &value,
                   const float &maximum) {
  return maximum > 0.f ? value / maximum : 0.f;
}

DATA_SOURCE_FILTER("low_health", IsLowHealth, bool, const float &health,
                   const float &maxHealth) {
  return maxHealth > 0.f && health / maxHealth < LowHealthRatio;
}
} // namespace zorynth
