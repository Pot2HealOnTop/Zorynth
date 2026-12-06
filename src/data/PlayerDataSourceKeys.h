#ifndef __PLAYER_DATA_SOURCE_KEYS
#define __PLAYER_DATA_SOURCE_KEYS

#include "data/DataSourceKey.h"
#include "data/FilteredDataSourceKey.h"

namespace zorynth {
inline float ComputeRatio(const float &value, const float &maximum) {
  return maximum > 0.f ? value / maximum : 0.f;
}

inline constexpr DataSourceKey<float> PlayerHealth{"player.health"};
inline constexpr DataSourceKey<float> PlayerMaxHealth{"player.max_health"};
inline constexpr FilteredDataSourceKey<float, float, float> PlayerHealthRatio{
    "player.health_ratio", ComputeRatio, PlayerHealth, PlayerMaxHealth};
} // namespace zorynth

#endif // __PLAYER_DATA_SOURCE_KEYS
