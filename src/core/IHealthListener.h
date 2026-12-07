#ifndef __IHEALTH_LISTENER
#define __IHEALTH_LISTENER

#include "core/Handle.h"

namespace zorynth {
class HealthComponent;
struct DamageEvent;

class IHealthListener {
public:
  virtual ~IHealthListener() = default;

  virtual void OnDamaged(Handle<HealthComponent>, const DamageEvent &) {}
  virtual void OnDeath(Handle<HealthComponent>) {}
};
} // namespace zorynth

#endif // __IHEALTH_LISTENER
