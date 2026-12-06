#include "data/PlayerDataSourceKeys.h"
#include "data/DataSourceDeclaration.h"

namespace {
const zorynth::DataSourceRegistration
    PlayerHealthRegistration(zorynth::PlayerHealth);
const zorynth::DataSourceRegistration
    PlayerMaxHealthRegistration(zorynth::PlayerMaxHealth);
const zorynth::FilteredDataSourceRegistration
    PlayerHealthRatioRegistration(zorynth::PlayerHealthRatio);
} // namespace
