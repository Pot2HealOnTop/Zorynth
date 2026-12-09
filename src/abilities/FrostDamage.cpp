#include "abilities/FrostDamage.h"
#include "components/FrostComponent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/PolymorphicType.h"

REGISTER_POLYMORPHIC(Damage, FrostDamage);

bool zorynth::FrostDamage::Apply(Handle<HealthComponent> health,
                                 sf::Vector2f direction) {
  if (!m_hit.Apply(health, direction)) {
    return false;
  }
  Freeze(health);
  return true;
}

void zorynth::FrostDamage::Describe(FieldVisitor &visitor) {
  m_hit.Describe(visitor);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  float speedMultiplier = m_speedMultiplier;
  visitor.Field("speed_multiplier", speedMultiplier);
  SetSpeedMultiplier(speedMultiplier);
  visitor.Field("tint", m_tint);
}

void zorynth::FrostDamage::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("FrostDamage::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::FrostDamage::SetSpeedMultiplier(float speedMultiplier) {
  if (speedMultiplier < 0.f) {
    Fatal("FrostDamage::SetSpeedMultiplier: negative multiplier");
  }
  m_speedMultiplier = speedMultiplier;
}

void zorynth::FrostDamage::Freeze(Handle<HealthComponent> health) {
  Entity &target = health.Get().GetOwner().Get();
  Handle<FrostComponent> frost = target.GetComponent<FrostComponent>();
  if (!frost.IsValid()) {
    frost = target.AddComponent<FrostComponent>();
  }
  FrostComponent &freezing = frost.Get();
  freezing.SetDuration(m_duration);
  freezing.SetSpeedMultiplier(m_speedMultiplier);
  freezing.SetTint(m_tint);
  freezing.Start();
}
