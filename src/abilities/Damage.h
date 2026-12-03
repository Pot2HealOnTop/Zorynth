#ifndef __DAMAGE
#define __DAMAGE

#include "components/HealthComponent.h"

namespace zorynth {
class Damage {
public:
  Damage();
  virtual ~Damage();

  virtual bool Apply(Handle<HealthComponent> health) = 0;
};
} // namespace zorynth

#endif // __DAMAGE
