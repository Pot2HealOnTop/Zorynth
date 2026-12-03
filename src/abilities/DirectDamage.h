#ifndef __DIRECT_DAMAGE
#define __DIRECT_DAMAGE

#include "abilities/Damage.h"
#include "components/HealthComponent.h"
#include "core/Handle.h"
namespace zorynth {
class DirectDamage : public Damage {
public:
  explicit DirectDamage(float amount) : m_amount(amount) {}
  virtual bool Apply(Handle<HealthComponent> health);

  float GetAmount() const;
  void SetAmount(float amount);

private:
  float m_amount;
};
} // namespace zorynth

#endif // __DIRECT_DAMAGE
