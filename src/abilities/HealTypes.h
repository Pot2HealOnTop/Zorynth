#ifndef __HEAL_TYPES
#define __HEAL_TYPES

#include "abilities/DirectHeal.h"
#include "abilities/Heal.h"
#include "core/PolymorphicType.h"

namespace zorynth {
template <> struct PolymorphicTypes<Heal> {
  static constexpr PolymorphicType<Heal> List[] = {
      {"DirectHeal", CreatePolymorphic<Heal, DirectHeal>,
       IsPolymorphicInstance<Heal, DirectHeal>},
  };
};
} // namespace zorynth

#endif // __HEAL_TYPES
