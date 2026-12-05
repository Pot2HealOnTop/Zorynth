#ifndef __DAMAGE_TYPES
#define __DAMAGE_TYPES

#include "abilities/Damage.h"
#include "abilities/DirectDamage.h"
#include "core/PolymorphicType.h"

namespace zorynth {
template <> struct PolymorphicTypes<Damage> {
  static constexpr PolymorphicType<Damage> List[] = {
      {"DirectDamage", CreatePolymorphic<Damage, DirectDamage>,
       IsPolymorphicInstance<Damage, DirectDamage>},
  };
};
} // namespace zorynth

#endif // __DAMAGE_TYPES
