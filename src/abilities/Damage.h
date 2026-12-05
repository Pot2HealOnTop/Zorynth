#ifndef __DAMAGE
#define __DAMAGE

#include "components/HealthComponent.h"

namespace zorynth {
class FieldVisitor;

class Damage {
public:
  Damage();
  virtual ~Damage();

  virtual bool Apply(Handle<HealthComponent> health) = 0;
  virtual void Describe(FieldVisitor &visitor) = 0;
};
} // namespace zorynth

#endif // __DAMAGE
