#ifndef __BURN_COMPONENT
#define __BURN_COMPONENT

#include "components/DamageOverTimeComponent.h"

namespace zorynth {
class BurnComponent : public DamageOverTimeComponent {
public:
  explicit BurnComponent(Handle<Entity> owner)
      : DamageOverTimeComponent(owner) {}
};
} // namespace zorynth

#endif // __BURN_COMPONENT
