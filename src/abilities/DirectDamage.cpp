#include "DirectDamage.h"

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
