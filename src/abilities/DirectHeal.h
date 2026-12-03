#ifndef __DIRECT_HEAL
#define __DIRECT_HEAL

#include "abilities/Heal.h"
#include "core/Handle.h"
namespace zorynth {
class DirectHeal : public Heal {
public:
  explicit DirectHeal(float amount) : m_amount(amount) {}
  void SetAmount(float amount);
  float GetAmount() const;

  virtual bool Apply(Handle<HealthComponent> health);

private:
  float m_amount;
};
} // namespace zorynth

#endif // __DIRECT_HEAL
