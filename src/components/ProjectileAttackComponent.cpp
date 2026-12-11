#include "components/ProjectileAttackComponent.h"
#include "abilities/Damage.h"
#include "components/ProjectileComponent.h"
#include "components/StatsComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

REGISTER_COMPONENT(ProjectileAttackComponent);

zorynth::ProjectileAttackComponent::ProjectileAttackComponent(
    Handle<Entity> owner)
    : AttackComponent(owner) {}

void zorynth::ProjectileAttackComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("ProjectileAttackComponent::Initialize: no sensor to aim with");
  }
  if (!m_projectile.IsValid()) {
    Fatal("ProjectileAttackComponent::Initialize: no projectile entity");
  }
  m_cooldownElapsed = m_cooldown;
}

void zorynth::ProjectileAttackComponent::Update(const GameContext &context) {
  if (m_cooldownElapsed < m_cooldown) {
    m_cooldownElapsed += context.ElapsedTime;
  }
  if (IsAutoTrigger()) {
    Trigger();
  }
}

void zorynth::ProjectileAttackComponent::CleanUp(const GameContext &) {}

void zorynth::ProjectileAttackComponent::Describe(FieldVisitor &visitor) {
  AttackComponent::Describe(visitor);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  visitor.Field("projectile", m_projectile);
  sf::Time cooldown = m_cooldown;
  visitor.Field("cooldown", cooldown);
  SetCooldown(cooldown);
}

bool zorynth::ProjectileAttackComponent::Trigger() {
  if (m_cooldownElapsed < m_cooldown || !m_sensor.IsValid()) {
    return false;
  }
  const TargetSensorComponent &sensor = m_sensor.Get();
  const int nearest = sensor.FindNearest();
  if (nearest < 0) {
    return false;
  }
  const sf::Vector2f from = sensor.GetCenter();
  const sf::Vector2f toTarget = sensor.GetTargetPosition(nearest) - from;
  if (toTarget != sf::Vector2f{}) {
    m_aim = toTarget.angle();
  }
  m_cooldownElapsed = sf::Time::Zero;
  Launch(from, m_aim);
  NotifyStarted();
  return true;
}

void zorynth::ProjectileAttackComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("ProjectileAttackComponent::SetSensor: sensor owned by another "
          "entity");
  }
  m_sensor = sensor;
}

void zorynth::ProjectileAttackComponent::SetCooldown(sf::Time cooldown) {
  if (cooldown < sf::Time::Zero) {
    Fatal("ProjectileAttackComponent::SetCooldown: negative cooldown");
  }
  m_cooldown = cooldown;
}

void zorynth::ProjectileAttackComponent::Launch(sf::Vector2f from,
                                                sf::Angle aim) {
  Entity &owner = GetOwner().Get();
  const Handle<Entity> spawned = owner.GetWorld().Spawn(m_projectile);
  const Handle<ProjectileComponent> projectile =
      spawned.Get().GetComponent<ProjectileComponent>();
  if (!projectile.IsValid()) {
    Fatal("ProjectileAttackComponent::Launch: the projectile entity needs a "
          "projectile component");
  }
  const Handle<StatsComponent> stats = StatsComponent::FindAbove(owner);
  Damage *damage = projectile.Get().GetDamage();
  if (stats.IsValid() && damage != nullptr) {
    damage->SetAmount(stats.Get().Apply(Stat::Damage, damage->GetAmount()));
  }
  projectile.Get().Launch(from, aim);
}
