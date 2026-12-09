#ifndef __STAT
#define __STAT

#include "core/EnumName.h"
#include <cstdint>

namespace zorynth {
enum class Stat : std::uint8_t {
  Damage,
  Speed,
  MaxHealth,
  Range,
  AuraRange,
  SpawnInterval,
  Cooldown
};

inline constexpr EnumName<Stat> StatNames[] = {
    {"damage", Stat::Damage},
    {"speed", Stat::Speed},
    {"max_health", Stat::MaxHealth},
    {"range", Stat::Range},
    {"aura_range", Stat::AuraRange},
    {"spawn_interval", Stat::SpawnInterval},
    {"cooldown", Stat::Cooldown},
};
} // namespace zorynth

#endif // __STAT
