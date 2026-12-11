#include "components/SpinAttackComponent.h"
#include "components/HealthComponent.h"
#include "components/OrbitComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(SpinAttackComponent);

namespace {
constexpr float FullTurnDegrees = 360.f;

sf::Angle AngleOf(sf::Vector2f direction) {
  return direction == sf::Vector2f{} ? sf::Angle::Zero : direction.angle();
}

sf::Vector2f NormalizedOrZero(sf::Vector2f vector) {
  return vector == sf::Vector2f{} ? vector : vector.normalized();
}
} // namespace

zorynth::SpinAttackComponent::SpinAttackComponent(Handle<Entity> owner)
    : AttackComponent(owner) {}

void zorynth::SpinAttackComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("SpinAttackComponent::Initialize: no sensor to read");
  }
  m_cooldownElapsed = m_cooldown;
  SetVisualVisible(false);
}

void zorynth::SpinAttackComponent::Update(const GameContext &context) {
  if (m_cooldownElapsed < m_cooldown) {
    m_cooldownElapsed += context.ElapsedTime;
  }
  if (m_isSpinning) {
    m_spinElapsed += context.ElapsedTime;
    if (m_spinElapsed >= m_duration) {
      Finish();
      return;
    }
    if (m_orbit.IsValid()) {
      m_orbit.Get().SetAngle(m_startAngle + GetSweptArc());
    }
    HitSweptTargets();
    return;
  }
  if (IsAutoTrigger()) {
    Trigger();
  }
}

void zorynth::SpinAttackComponent::CleanUp(const GameContext &) {
  m_isSpinning = false;
  m_hitTargetCount = 0;
}

void zorynth::SpinAttackComponent::Describe(FieldVisitor &visitor) {
  AttackComponent::Describe(visitor);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<OrbitComponent> orbit = m_orbit;
  visitor.Field("orbit", orbit);
  SetOrbit(orbit);
  visitor.Field("damage", m_damage);
  sf::Time cooldown = m_cooldown;
  visitor.Field("cooldown", cooldown);
  SetCooldown(cooldown);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  int turnCount = m_turnCount;
  visitor.Field("turns", turnCount);
  SetTurnCount(turnCount);
}

bool zorynth::SpinAttackComponent::Trigger() {
  if (m_isSpinning || m_cooldownElapsed < m_cooldown || !m_sensor.IsValid()) {
    return false;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const int nearest = sensor.FindNearest();
  if (nearest < 0) {
    return false;
  }
  m_isSpinning = true;
  NotifyStarted();
  SetVisualVisible(true);
  m_spinElapsed = sf::Time::Zero;
  m_cooldownElapsed = sf::Time::Zero;
  m_hitTargetCount = 0;
  m_damagedCount = 0;
  m_startAngle =
      AngleOf(sensor.GetTargetPosition(nearest) - sensor.GetCenter());
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetPaused(true);
    m_orbit.Get().SetAngle(m_startAngle);
  }
  HitSweptTargets();
  return true;
}

sf::Angle zorynth::SpinAttackComponent::GetSweptArc() const {
  const sf::Angle total =
      sf::degrees(FullTurnDegrees * static_cast<float>(m_turnCount));
  return m_isSpinning ? total * (m_spinElapsed / m_duration) : total;
}

void zorynth::SpinAttackComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("SpinAttackComponent::SetSensor: sensor owned by another entity");
  }
  m_sensor = sensor;
}

void zorynth::SpinAttackComponent::SetOrbit(Handle<OrbitComponent> orbit) {
  if (orbit.IsValid() && orbit.Get().GetOwner() != GetOwner()) {
    Fatal("SpinAttackComponent::SetOrbit: orbit owned by another entity");
  }
  m_orbit = orbit;
}

void zorynth::SpinAttackComponent::SetCooldown(sf::Time cooldown) {
  if (cooldown < sf::Time::Zero) {
    Fatal("SpinAttackComponent::SetCooldown: negative cooldown");
  }
  m_cooldown = cooldown;
}

void zorynth::SpinAttackComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("SpinAttackComponent::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::SpinAttackComponent::SetTurnCount(int turnCount) {
  if (turnCount <= 0) {
    Fatal("SpinAttackComponent::SetTurnCount: turn count must be positive");
  }
  m_turnCount = turnCount;
}

void zorynth::SpinAttackComponent::Finish() {
  m_isSpinning = false;
  SetLastHitCount(m_damagedCount);
  SetVisualVisible(false);
  m_hitTargetCount = 0;
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetAngle(m_startAngle);
    m_orbit.Get().SetPaused(false);
  }
}

void zorynth::SpinAttackComponent::HitSweptTargets() {
  if (!m_damage || !m_sensor.IsValid()) {
    return;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const sf::Vector2f center = sensor.GetCenter();
  const sf::Angle swept = GetSweptArc();
  for (int index = 0; index < sensor.GetTargetCount(); index++) {
    const Handle<Entity> entity = sensor.GetTarget(index).OwnerEntity;
    if (!entity.IsValid() || HasHit(entity) ||
        m_hitTargetCount >= TargetSensorComponent::MaxTargets) {
      continue;
    }
    const sf::Vector2f toTarget = sensor.GetTargetPosition(index) - center;
    const sf::Angle delta = (AngleOf(toTarget) - m_startAngle).wrapUnsigned();
    if (delta > swept) {
      continue;
    }
    m_hitTargets[m_hitTargetCount] = entity;
    m_hitTargetCount++;
    if (m_damage->Apply(entity.Get().GetComponent<HealthComponent>(),
                        NormalizedOrZero(toTarget))) {
      m_damagedCount++;
    }
  }
}

bool zorynth::SpinAttackComponent::HasHit(Handle<Entity> entity) const {
  for (int index = 0; index < m_hitTargetCount; index++) {
    if (m_hitTargets[index] == entity) {
      return true;
    }
  }
  return false;
}
