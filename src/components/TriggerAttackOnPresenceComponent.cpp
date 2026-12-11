#include "components/TriggerAttackOnPresenceComponent.h"
#include "components/AttackComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(TriggerAttackOnPresenceComponent);

zorynth::TriggerAttackOnPresenceComponent::TriggerAttackOnPresenceComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::TriggerAttackOnPresenceComponent::Initialize(
    const GameContext &) {
  if (!m_attack.IsValid() || !m_sensor.IsValid()) {
    Fatal("TriggerAttackOnPresenceComponent::Initialize: needs an attack and "
          "a sensor");
  }
  m_presenceElapsed = sf::Time::Zero;
}

void zorynth::TriggerAttackOnPresenceComponent::Update(
    const GameContext &context) {
  if (!m_attack.IsValid() || !m_sensor.IsValid()) {
    return;
  }
  if (m_sensor.Get().GetTargetCount() == 0) {
    m_presenceElapsed = sf::Time::Zero;
    return;
  }
  m_presenceElapsed += context.ElapsedTime;
  if (m_presenceElapsed >= m_presenceTime && m_attack.Get().Trigger()) {
    m_presenceElapsed = sf::Time::Zero;
  }
}

void zorynth::TriggerAttackOnPresenceComponent::CleanUp(const GameContext &) {
  m_presenceElapsed = sf::Time::Zero;
}

void zorynth::TriggerAttackOnPresenceComponent::Describe(
    FieldVisitor &visitor) {
  Handle<AttackComponent> attack = m_attack;
  visitor.Field("attack", attack);
  SetAttack(attack);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  sf::Time presenceTime = m_presenceTime;
  visitor.Field("presence_time", presenceTime);
  SetPresenceTime(presenceTime);
}

void zorynth::TriggerAttackOnPresenceComponent::SetAttack(
    Handle<AttackComponent> attack) {
  if (attack.IsValid() && attack.Get().GetOwner() != GetOwner()) {
    Fatal("TriggerAttackOnPresenceComponent::SetAttack: attack owned by "
          "another entity");
  }
  m_attack = attack;
}

void zorynth::TriggerAttackOnPresenceComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("TriggerAttackOnPresenceComponent::SetSensor: sensor owned by "
          "another entity");
  }
  m_sensor = sensor;
}

void zorynth::TriggerAttackOnPresenceComponent::SetPresenceTime(
    sf::Time presenceTime) {
  if (presenceTime < sf::Time::Zero) {
    Fatal("TriggerAttackOnPresenceComponent::SetPresenceTime: negative time");
  }
  m_presenceTime = presenceTime;
}
