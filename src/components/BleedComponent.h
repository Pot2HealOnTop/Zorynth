#ifndef __BLEED_COMPONENT
#define __BLEED_COMPONENT

#include "components/DamageOverTimeComponent.h"

namespace zorynth {
class BleedComponent : public DamageOverTimeComponent {
public:
  explicit BleedComponent(Handle<Entity> owner)
      : DamageOverTimeComponent(owner) {}
};
} // namespace zorynth

#endif // __BLEED_COMPONENT
