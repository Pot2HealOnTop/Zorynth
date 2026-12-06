#ifndef __PLAYER_DATA_SOURCE_KEYS
#define __PLAYER_DATA_SOURCE_KEYS

#include "data/DataSourceKey.h"

namespace zorynth {
inline constexpr DataSourceKey<float> PlayerHealth{"player.health"};
inline constexpr DataSourceKey<float> PlayerMaxHealth{"player.max_health"};
} // namespace zorynth

#endif // __PLAYER_DATA_SOURCE_KEYS
