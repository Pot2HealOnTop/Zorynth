#include "DirectHeal.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

namespace {
const zorynth::PolymorphicRegistration<zorynth::Heal, zorynth::DirectHeal>
    Registration("DirectHeal");
} // namespace

float zorynth::DirectHeal::GetAmount() const { return m_amount; }

void zorynth::DirectHeal::SetAmount(float amount) { m_amount = amount; }

bool zorynth::DirectHeal::Apply(Handle<HealthComponent> health) {
  if (!health.IsValid()) {
    return false;
  }

  float healthAmount = health.Get().GetHealth();
  health.Get().SetHealth(healthAmount + m_amount);
  return true;
}

void zorynth::DirectHeal::Describe(FieldVisitor &visitor) {
  visitor.Field("amount", m_amount);
}
