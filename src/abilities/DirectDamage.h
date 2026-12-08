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
  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override;
  void SetAmount(float amount) override;

  void SetKnockback(float knockback);
  float GetKnockback() const { return m_knockback; }

private:
  float m_amount = 0.f;
  float m_knockback = 0.f;
};
} // namespace zorynth

#endif // __DIRECT_DAMAGE
