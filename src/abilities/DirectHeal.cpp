#include "DirectHeal.h"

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
