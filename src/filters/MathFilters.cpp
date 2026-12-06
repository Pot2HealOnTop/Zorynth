#include "filters/MathFilters.h"
#include "data/DataSourceFilter.h"

namespace zorynth {
DATA_SOURCE_FILTER("ratio", ComputeRatio, float, const float &value,
                   const float &maximum) {
  return maximum > 0.f ? value / maximum : 0.f;
}
} // namespace zorynth
