#include "DirectDamage.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

namespace {
const zorynth::PolymorphicRegistration<zorynth::Damage, zorynth::DirectDamage>
    Registration("DirectDamage");
} // namespace

void zorynth::DirectDamage::SetAmount(float amount) { m_amount = amount; }

float zorynth::DirectDamage::GetAmount() const { return m_amount; }

bool zorynth::DirectDamage::Apply(Handle<HealthComponent> health) {
  if (!health.IsValid()) {
    return false;
  }

  float healthAmount = health.Get().GetHealth();
  health.Get().SetHealth(healthAmount - m_amount);

  return true;
}

void zorynth::DirectDamage::Describe(FieldVisitor &visitor) {
  visitor.Field("amount", m_amount);
}
