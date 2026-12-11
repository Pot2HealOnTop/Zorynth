#ifndef __BOSS_DATA_SOURCE_KEYS
#define __BOSS_DATA_SOURCE_KEYS

#include "data/DataSourceKey.h"
#include "data/FilteredDataSourceKey.h"
#include "filters/MathFilters.h"

namespace zorynth {
inline constexpr DataSourceKey<float> BossHealth{"boss.health"};
inline constexpr DataSourceKey<float> BossMaxHealth{"boss.max_health"};
inline constexpr FilteredDataSourceKey<float, float, float> BossHealthRatio{
    "boss.health_ratio", ComputeRatio, BossHealth, BossMaxHealth};
inline constexpr DataSourceKey<bool> BossActive{"boss.active"};
} // namespace zorynth

#endif // __BOSS_DATA_SOURCE_KEYS
