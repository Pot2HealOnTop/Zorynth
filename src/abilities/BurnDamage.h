#ifndef __BURN_DAMAGE
#define __BURN_DAMAGE

#include "abilities/DamageOverTime.h"

namespace zorynth {
class BurnDamage : public DamageOverTime {
protected:
  Handle<DamageOverTimeComponent> FindOrAddEffect(Entity &target) override;
};
} // namespace zorynth

#endif // __BURN_DAMAGE
