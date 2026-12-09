#ifndef __BLEED_DAMAGE
#define __BLEED_DAMAGE

#include "abilities/DamageOverTime.h"

namespace zorynth {
class BleedDamage : public DamageOverTime {
protected:
  Handle<DamageOverTimeComponent> FindOrAddEffect(Entity &target) override;
};
} // namespace zorynth

#endif // __BLEED_DAMAGE
