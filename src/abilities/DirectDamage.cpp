#include "DirectDamage.h"
#include "core/DamageEvent.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, DirectDamage);

void zorynth::DirectDamage::SetAmount(float amount) { m_amount = amount; }

float zorynth::DirectDamage::GetAmount() const { return m_amount; }

void zorynth::DirectDamage::SetKnockback(float knockback) {
  if (knockback < 0.f) {
    Fatal("DirectDamage::SetKnockback: negative knockback");
  }
  m_knockback = knockback;
}

bool zorynth::DirectDamage::Apply(Handle<HealthComponent> health,
                                  sf::Vector2f direction) {
  if (!health.IsValid()) {
    return false;
  }
  return health.Get().TakeDamage(
      DamageEvent{m_amount, direction, m_knockback, this});
}

void zorynth::DirectDamage::Describe(FieldVisitor &visitor) {
  visitor.Field("amount", m_amount);
  float knockback = m_knockback;
  visitor.Field("knockback", knockback);
  SetKnockback(knockback);
}
