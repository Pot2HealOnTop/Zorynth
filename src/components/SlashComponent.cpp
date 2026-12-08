#include "components/SlashComponent.h"
#include "components/HealthComponent.h"
#include "components/OrbitComponent.h"
#include "components/SpriteComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

namespace {
sf::Angle AngleOf(sf::Vector2f direction) {
  return direction == sf::Vector2f{} ? sf::Angle::Zero : direction.angle();
}

sf::Vector2f NormalizedOrZero(sf::Vector2f vector) {
  return vector == sf::Vector2f{} ? vector : vector.normalized();
}

REGISTER_COMPONENT(SlashComponent);
} // namespace

zorynth::SlashComponent::SlashComponent(Handle<Entity> owner)
    : AttackComponent(owner) {}

void zorynth::SlashComponent::SetSensor(Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("SlashComponent::SetSensor: sensor owned by another entity");
  }
  m_sensor = sensor;
}

void zorynth::SlashComponent::SetOrbit(Handle<OrbitComponent> orbit) {
  if (orbit.IsValid() && orbit.Get().GetOwner() != GetOwner()) {
    Fatal("SlashComponent::SetOrbit: orbit owned by another entity");
  }
  m_orbit = orbit;
}

void zorynth::SlashComponent::SetVisual(Handle<SpriteComponent> visual) {
  if (visual.IsValid() && visual.Get().GetOwner() != GetOwner()) {
    Fatal("SlashComponent::SetVisual: visual owned by another entity");
  }
  m_visual = visual;
}

void zorynth::SlashComponent::Initialize(const GameContext &) {
  m_cooldownElapsed = m_cooldown;
  SetVisualVisible(false);
}

void zorynth::SlashComponent::Update(const GameContext &context) {
  if (m_cooldownElapsed < m_cooldown) {
    m_cooldownElapsed += context.ElapsedTime;
  }
  if (m_isSlashing) {
    m_slashElapsed += context.ElapsedTime;
    if (m_slashElapsed >= GetCurrentDuration()) {
      Finish();
      return;
    }
    if (m_orbit.IsValid()) {
      m_orbit.Get().SetAngle(m_startAngle + GetSweptArc());
    }
    return;
  }
  if (IsAutoTrigger()) {
    Trigger();
  }
}

bool zorynth::SlashComponent::Trigger() {
  if (m_isSlashing || m_cooldownElapsed < m_cooldown || !m_sensor.IsValid()) {
    return false;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const int nearest = sensor.FindNearest();
  if (nearest < 0) {
    return false;
  }
  const sf::Vector2f center = sensor.GetCenter();
  const sf::Angle reference =
      AngleOf(sensor.GetTargetPosition(nearest) - center);
  sf::Angle first = sf::Angle::Zero;
  sf::Angle last = sf::Angle::Zero;
  for (int index = 0; index < sensor.GetTargetCount(); index++) {
    const sf::Angle delta =
        (AngleOf(sensor.GetTargetPosition(index) - center) - reference)
            .wrapSigned();
    first = delta < first ? delta : first;
    last = delta > last ? delta : last;
  }
  first -= m_margin;
  last += m_margin;
  sf::Angle arc = last - first;
  arc = arc < m_minArc ? m_minArc : arc;
  arc = arc > m_maxArc ? m_maxArc : arc;
  Start(reference + (first + last) / 2.f - arc / 2.f, arc);
  return true;
}

void zorynth::SlashComponent::CleanUp(const GameContext &) {
  m_isSlashing = false;
  m_isFinisher = false;
  m_comboCount = 0;
  m_hitTargetCount = 0;
}

void zorynth::SlashComponent::SetCooldown(sf::Time cooldown) {
  if (cooldown < sf::Time::Zero) {
    Fatal("SlashComponent::SetCooldown: negative cooldown");
  }
  m_cooldown = cooldown;
}

void zorynth::SlashComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("SlashComponent::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::SlashComponent::SetArcLimits(sf::Angle minArc, sf::Angle maxArc) {
  if (minArc < sf::Angle::Zero || minArc > maxArc ||
      maxArc > sf::degrees(360.f)) {
    Fatal("SlashComponent::SetArcLimits: invalid arc limits");
  }
  m_minArc = minArc;
  m_maxArc = maxArc;
}

void zorynth::SlashComponent::SetMargin(sf::Angle margin) {
  if (margin < sf::Angle::Zero) {
    Fatal("SlashComponent::SetMargin: negative margin");
  }
  m_margin = margin;
}

sf::Angle zorynth::SlashComponent::GetSweptArc() const {
  if (!m_isSlashing) {
    return m_isFinisher ? sf::Angle::Zero : m_arc;
  }
  const sf::Time duration = GetCurrentDuration();
  const float progress =
      m_slashElapsed < duration ? m_slashElapsed / duration : 1.f;
  if (!m_isFinisher) {
    return m_arc * progress;
  }
  return progress < 0.5f ? m_arc * (progress * 2.f)
                         : m_arc * (2.f - progress * 2.f);
}

void zorynth::SlashComponent::SetComboLength(int comboLength) {
  if (comboLength < 0) {
    Fatal("SlashComponent::SetComboLength: negative combo length");
  }
  m_comboLength = comboLength;
}

sf::Time zorynth::SlashComponent::GetCurrentDuration() const {
  return m_isFinisher ? m_duration * 2.f : m_duration;
}

zorynth::Damage *zorynth::SlashComponent::GetCurrentDamage() {
  if (m_isFinisher && m_finisherDamage) {
    return m_finisherDamage.get();
  }
  return m_damage.get();
}

void zorynth::SlashComponent::Start(sf::Angle startAngle, sf::Angle arc) {
  m_isSlashing = true;
  m_slashElapsed = sf::Time::Zero;
  m_cooldownElapsed = sf::Time::Zero;
  m_startAngle = startAngle;
  m_arc = arc;
  m_comboCount++;
  m_isFinisher = m_comboLength > 0 && m_comboCount % m_comboLength == 0;
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetPaused(true);
    m_orbit.Get().SetAngle(m_startAngle);
  }
  SetVisualVisible(true);
  CollectTargetsInArc();
}

void zorynth::SlashComponent::Finish() {
  m_isSlashing = false;
  DamageCollectedTargets();
  if (m_orbit.IsValid()) {
    m_orbit.Get().SetAngle(m_startAngle + GetSweptArc());
    m_orbit.Get().SetPaused(false);
  }
  SetVisualVisible(false);
}

void zorynth::SlashComponent::CollectTargetsInArc() {
  m_hitTargetCount = 0;
  if (!m_sensor.IsValid()) {
    return;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const sf::Vector2f center = sensor.GetCenter();
  for (int index = 0; index < sensor.GetTargetCount(); index++) {
    const Handle<Entity> entity = sensor.GetTarget(index).OwnerEntity;
    if (!entity.IsValid()) {
      continue;
    }
    const sf::Vector2f toTarget = sensor.GetTargetPosition(index) - center;
    const sf::Angle delta = (AngleOf(toTarget) - m_startAngle).wrapUnsigned();
    if (delta <= m_arc) {
      m_hitTargets[m_hitTargetCount] = entity;
      m_hitDirections[m_hitTargetCount] = NormalizedOrZero(toTarget);
      m_hitTargetCount++;
    }
  }
}

void zorynth::SlashComponent::DamageCollectedTargets() {
  const int hitTargetCount = m_hitTargetCount;
  m_hitTargetCount = 0;
  Damage *damage = GetCurrentDamage();
  if (damage == nullptr) {
    return;
  }
  for (int index = 0; index < hitTargetCount; index++) {
    const Handle<Entity> entity = m_hitTargets[index];
    if (entity.IsValid()) {
      damage->Apply(entity.Get().GetComponent<HealthComponent>(),
                    m_hitDirections[index]);
    }
  }
}

void zorynth::SlashComponent::SetVisualVisible(bool isVisible) {
  if (m_visual.IsValid()) {
    m_visual.Get().SetVisible(isVisible);
  }
}

void zorynth::SlashComponent::Describe(FieldVisitor &visitor) {
  AttackComponent::Describe(visitor);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<OrbitComponent> orbit = m_orbit;
  visitor.Field("orbit", orbit);
  SetOrbit(orbit);
  Handle<SpriteComponent> visual = m_visual;
  visitor.Field("visual", visual);
  SetVisual(visual);
  visitor.Field("damage", m_damage);
  visitor.Field("finisher_damage", m_finisherDamage);
  int comboLength = m_comboLength;
  visitor.Field("combo_length", comboLength);
  SetComboLength(comboLength);
  sf::Time cooldown = m_cooldown;
  visitor.Field("cooldown", cooldown);
  SetCooldown(cooldown);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  sf::Angle minArc = m_minArc;
  sf::Angle maxArc = m_maxArc;
  visitor.Field("min_arc", minArc);
  visitor.Field("max_arc", maxArc);
  SetArcLimits(minArc, maxArc);
  sf::Angle margin = m_margin;
  visitor.Field("margin", margin);
  SetMargin(margin);
}
