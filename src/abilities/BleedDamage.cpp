#include "abilities/BleedDamage.h"
#include "components/BleedComponent.h"
#include "components/Transform.h"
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
  StartBleeding(health);
  return true;
}

void zorynth::BleedDamage::StartBleeding(Handle<HealthComponent> health) {
  Entity &target = health.Get().GetOwner().Get();
  Handle<BleedComponent> bleed = target.GetComponent<BleedComponent>();
  if (!bleed.IsValid()) {
    bleed = target.AddComponent<BleedComponent>();
  }
  BleedComponent &bleeding = bleed.Get();
  bleeding.SetHealth(health);
  bleeding.SetTransform(target.GetComponent<Transform>());
  bleeding.SetDrip(m_drip);
  bleeding.SetDuration(m_duration);
  bleeding.SetTickInterval(m_tickInterval);
  bleeding.Start(m_hit.GetAmount() * m_tickRatio);
}

void zorynth::BleedDamage::Describe(FieldVisitor &visitor) {
  m_hit.Describe(visitor);
  float tickRatio = m_tickRatio;
  visitor.Field("tick_ratio", tickRatio);
  SetTickRatio(tickRatio);
  visitor.Field("drip", m_drip);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  sf::Time tickInterval = m_tickInterval;
  visitor.Field("tick_interval", tickInterval);
  SetTickInterval(tickInterval);
}

void zorynth::BleedDamage::SetTickRatio(float tickRatio) {
  if (tickRatio < 0.f) {
    Fatal("BleedDamage::SetTickRatio: negative ratio");
  }
  m_tickRatio = tickRatio;
}

void zorynth::BleedDamage::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("BleedDamage::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::BleedDamage::SetTickInterval(sf::Time tickInterval) {
  if (tickInterval <= sf::Time::Zero) {
    Fatal("BleedDamage::SetTickInterval: interval must be positive");
  }
  m_tickInterval = tickInterval;
}
