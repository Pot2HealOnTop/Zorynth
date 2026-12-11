#ifndef __PLAYER_DATA_SOURCE_KEYS
#define __PLAYER_DATA_SOURCE_KEYS

#include "data/DataSourceKey.h"
#include "data/FilteredDataSourceKey.h"
#include "filters/MathFilters.h"

namespace zorynth {
inline constexpr DataSourceKey<float> PlayerHealth{"player.health"};
inline constexpr DataSourceKey<float> PlayerMaxHealth{"player.max_health"};
inline constexpr FilteredDataSourceKey<float, float, float> PlayerHealthRatio{
    "player.health_ratio", ComputeRatio, PlayerHealth, PlayerMaxHealth};
inline constexpr FilteredDataSourceKey<bool, float, float> PlayerLowHealth{
    "player.low_health", IsLowHealth, PlayerHealth, PlayerMaxHealth};
inline constexpr DataSourceKey<float> PlayerLevel{"player.level"};
inline constexpr DataSourceKey<float> PlayerExperience{"player.experience"};
inline constexpr DataSourceKey<float> PlayerRequiredExperience{
    "player.required_experience"};
inline constexpr FilteredDataSourceKey<float, float, float>
    PlayerExperienceRatio{"player.experience_ratio", ComputeRatio,
                          PlayerExperience, PlayerRequiredExperience};
} // namespace zorynth

#endif // __PLAYER_DATA_SOURCE_KEYS
