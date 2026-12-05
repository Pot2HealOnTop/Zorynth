#ifndef __DIRECT_DAMAGE
#define __DIRECT_DAMAGE

#include "abilities/Damage.h"
#include "components/HealthComponent.h"
#include "core/Handle.h"
namespace zorynth {
class DirectDamage : public Damage {
public:
  DirectDamage() = default;
  explicit DirectDamage(float amount) : m_amount(amount) {}
  virtual bool Apply(Handle<HealthComponent> health);
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const;
  void SetAmount(float amount);

private:
  float m_amount = 0.f;
};
} // namespace zorynth

#endif // __DIRECT_DAMAGE
