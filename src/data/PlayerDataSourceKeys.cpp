#include "data/PlayerDataSourceKeys.h"
#include "data/DataSourceDeclaration.h"
#include "data/DataSourceFilter.h"

namespace {
const zorynth::DataSourceRegistration
    PlayerHealthRegistration(zorynth::PlayerHealth);
const zorynth::DataSourceRegistration
    PlayerMaxHealthRegistration(zorynth::PlayerMaxHealth);
const zorynth::FilteredDataSourceRegistration
    PlayerHealthRatioRegistration(zorynth::PlayerHealthRatio);
const zorynth::DataSourceFilterRegistration
    RatioFilterRegistration("ratio", zorynth::ComputeRatio);
} // namespace
