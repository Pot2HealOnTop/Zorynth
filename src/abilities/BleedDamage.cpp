#include "abilities/BleedDamage.h"
#include "components/BleedComponent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, BleedDamage);

bool zorynth::BleedDamage::Apply(Handle<HealthComponent> health,
                                 sf::Vector2f direction) {
  if (!m_hit.Apply(health, direction)) {
    return false;
  }
  const Handle<BleedComponent> bleed =
      health.Get().GetOwner().Get().GetComponent<BleedComponent>();
  if (bleed.IsValid()) {
    bleed.Get().Start(m_hit.GetAmount() * m_tickRatio);
  }
  return true;
}

void zorynth::BleedDamage::Describe(FieldVisitor &visitor) {
  m_hit.Describe(visitor);
  float tickRatio = m_tickRatio;
  visitor.Field("tick_ratio", tickRatio);
  SetTickRatio(tickRatio);
}

void zorynth::BleedDamage::SetTickRatio(float tickRatio) {
  if (tickRatio < 0.f) {
    Fatal("BleedDamage::SetTickRatio: negative ratio");
  }
  m_tickRatio = tickRatio;
}
