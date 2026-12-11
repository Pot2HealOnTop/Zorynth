#include "components/PulseAttackComponent.h"
#include "components/HealthComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(PulseAttackComponent);

namespace {
sf::Vector2f NormalizedOrZero(sf::Vector2f vector) {
  return vector == sf::Vector2f{} ? vector : vector.normalized();
}
} // namespace

zorynth::PulseAttackComponent::PulseAttackComponent(Handle<Entity> owner)
    : AttackComponent(owner) {}

void zorynth::PulseAttackComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("PulseAttackComponent::Initialize: no sensor to read");
  }
  m_elapsed = sf::Time::Zero;
}

void zorynth::PulseAttackComponent::Update(const GameContext &context) {
  if (m_elapsed < m_interval) {
    m_elapsed += context.ElapsedTime;
  }
  if (IsAutoTrigger()) {
    Trigger();
  }
}

void zorynth::PulseAttackComponent::CleanUp(const GameContext &) {}

void zorynth::PulseAttackComponent::Describe(FieldVisitor &visitor) {
  AttackComponent::Describe(visitor);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  visitor.Field("damage", m_damage);
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
}

bool zorynth::PulseAttackComponent::Trigger() {
  if (m_elapsed < m_interval || !m_sensor.IsValid() ||
      m_sensor.Get().GetTargetCount() == 0) {
    return false;
  }
  m_elapsed = sf::Time::Zero;
  HitSensedTargets();
  NotifyStarted();
  return true;
}

void zorynth::PulseAttackComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("PulseAttackComponent::SetSensor: sensor owned by another entity");
  }
  m_sensor = sensor;
}

void zorynth::PulseAttackComponent::SetInterval(sf::Time interval) {
  if (interval <= sf::Time::Zero) {
    Fatal("PulseAttackComponent::SetInterval: interval must be positive");
  }
  m_interval = interval;
}

void zorynth::PulseAttackComponent::HitSensedTargets() {
  if (!m_damage) {
    return;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const sf::Vector2f center = sensor.GetCenter();
  for (int index = 0; index < sensor.GetTargetCount(); index++) {
    const Handle<Entity> entity = sensor.GetTarget(index).OwnerEntity;
    if (!entity.IsValid()) {
      continue;
    }
    m_damage->Apply(entity.Get().GetComponent<HealthComponent>(),
                    NormalizedOrZero(sensor.GetTargetPosition(index) - center));
  }
}
