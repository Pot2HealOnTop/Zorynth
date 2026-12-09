#include "abilities/DamageOverTime.h"
#include "components/DamageOverTimeComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

bool zorynth::DamageOverTime::Apply(Handle<HealthComponent> health,
                                    sf::Vector2f direction) {
  if (!m_hit.Apply(health, direction)) {
    return false;
  }
  StartEffect(health);
  return true;
}

void zorynth::DamageOverTime::StartEffect(Handle<HealthComponent> health) {
  Entity &target = health.Get().GetOwner().Get();
  const Handle<DamageOverTimeComponent> effect = FindOrAddEffect(target);
  if (!effect.IsValid()) {
    return;
  }
  DamageOverTimeComponent &active = effect.Get();
  active.SetHealth(health);
  active.SetTransform(target.GetComponent<Transform>());
  active.SetParticles(m_particles);
  active.SetDuration(m_duration);
  active.SetTickInterval(m_tickInterval);
  active.Start(m_hit.GetAmount() * m_tickRatio);
}

zorynth::Handle<zorynth::DamageOverTimeComponent>
zorynth::DamageOverTime::FindOrAddEffect(Entity &) {
  return {};
}

void zorynth::DamageOverTime::Describe(FieldVisitor &visitor) {
  m_hit.Describe(visitor);
  float tickRatio = m_tickRatio;
  visitor.Field("tick_ratio", tickRatio);
  SetTickRatio(tickRatio);
  visitor.Field("particles", m_particles);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  sf::Time tickInterval = m_tickInterval;
  visitor.Field("tick_interval", tickInterval);
  SetTickInterval(tickInterval);
}

void zorynth::DamageOverTime::SetTickRatio(float tickRatio) {
  if (tickRatio < 0.f) {
    Fatal("DamageOverTime::SetTickRatio: negative ratio");
  }
  m_tickRatio = tickRatio;
}

void zorynth::DamageOverTime::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("DamageOverTime::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::DamageOverTime::SetTickInterval(sf::Time tickInterval) {
  if (tickInterval <= sf::Time::Zero) {
    Fatal("DamageOverTime::SetTickInterval: interval must be positive");
  }
  m_tickInterval = tickInterval;
}
