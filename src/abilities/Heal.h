#ifndef __HEAL
#define __HEAL

#include "components/HealthComponent.h"
#include "core/Handle.h"
namespace zorynth {
class Heal {
public:
  Heal();
  virtual ~Heal();
  virtual bool Apply(Handle<HealthComponent> health) = 0;
};
} // namespace zorynth

#endif // __HEAL
