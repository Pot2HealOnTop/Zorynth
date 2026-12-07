#include "DirectDamage.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, DirectDamage);

void zorynth::DirectDamage::SetAmount(float amount) { m_amount = amount; }

float zorynth::DirectDamage::GetAmount() const { return m_amount; }

bool zorynth::DirectDamage::Apply(Handle<HealthComponent> health) {
  if (!health.IsValid() || health.Get().IsDead()) {
    return false;
  }

  float healthAmount = health.Get().GetHealth();
  health.Get().SetHealth(healthAmount - m_amount);

  return true;
}

void zorynth::DirectDamage::Describe(FieldVisitor &visitor) {
  visitor.Field("amount", m_amount);
}
