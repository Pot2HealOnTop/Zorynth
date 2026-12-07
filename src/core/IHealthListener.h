#ifndef __IHEALTH_LISTENER
#define __IHEALTH_LISTENER

#include "core/Handle.h"

namespace zorynth {
class HealthComponent;

class IHealthListener {
public:
  virtual ~IHealthListener() = default;

  virtual void OnDeath(Handle<HealthComponent>) {}
};
} // namespace zorynth

#endif // __IHEALTH_LISTENER
