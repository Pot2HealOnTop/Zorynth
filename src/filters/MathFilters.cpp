#include "filters/MathFilters.h"
#include "data/DataSourceFilter.h"

namespace {
const zorynth::DataSourceFilterRegistration
    RatioFilterRegistration("ratio", zorynth::ComputeRatio);
} // namespace
