#include "components/ShootWhileStoppedComponent.h"
#include "components/MovementComponent.h"
#include "components/ProjectileComponent.h"
#include "components/StatsComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RandomGenerator.h"
#include "core/World.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

REGISTER_COMPONENT(ShootWhileStoppedComponent);

zorynth::ShootWhileStoppedComponent::ShootWhileStoppedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ShootWhileStoppedComponent::Initialize(const GameContext &) {
  if (!m_transform.IsValid() || !m_pattern || !m_projectile.IsValid()) {
    Fatal("ShootWhileStoppedComponent::Initialize: needs a transform, a "
          "pattern and a projectile");
  }
  if (!HasOrderedShotTimes()) {
    Fatal("ShootWhileStoppedComponent::Initialize: pattern shot times must "
          "not decrease");
  }
  if (m_pattern->ComputeDuration() > m_stopDuration) {
    Fatal("ShootWhileStoppedComponent::Initialize: the pattern lasts longer "
          "than the stop");
  }
  if (m_specialEvery > 0 && !m_specialProjectile.IsValid()) {
    Fatal("ShootWhileStoppedComponent::Initialize: special_every needs a "
          "special projectile");
  }
  m_cooldownElapsed = sf::Time::Zero;
  m_isStopped = false;
  m_stopCount = 0;
}

void zorynth::ShootWhileStoppedComponent::Update(const GameContext &context) {
  if (m_isStopped) {
    UpdateStop(context.ElapsedTime);
    return;
  }
  m_cooldownElapsed += context.ElapsedTime;
  if (m_cooldownElapsed >= m_cooldown && IsTargetInRange()) {
    StartStop(context.Random);
  }
}

void zorynth::ShootWhileStoppedComponent::CleanUp(const GameContext &) {
  if (m_isStopped) {
    EndStop();
  }
}

bool zorynth::ShootWhileStoppedComponent::IsTargetInRange() const {
  if (!m_target.IsValid()) {
    return false;
  }
  const sf::Vector2f toTarget =
      m_target.Get().GetPosition() - m_transform.Get().GetPosition();
  return toTarget != sf::Vector2f{} &&
         toTarget.lengthSquared() <= m_range * m_range;
}

bool zorynth::ShootWhileStoppedComponent::HasOrderedShotTimes() const {
  for (int index = 1; index < m_pattern->GetShotCount(); index++) {
    if (m_pattern->ComputeShotTime(index) <
        m_pattern->ComputeShotTime(index - 1)) {
      return false;
    }
  }
  return true;
}

void zorynth::ShootWhileStoppedComponent::StartStop(RandomGenerator &random) {
  m_isStopped = true;
  m_stopElapsed = sf::Time::Zero;
  m_firedCount = 0;
  m_stopCount++;
  m_specialShot = PickSpecialShot(random);
  m_aim =
      (m_target.Get().GetPosition() - m_transform.Get().GetPosition()).angle();
  if (m_movement.IsValid()) {
    m_movement.Get().SetRooted(true);
  }
  FireDueShots();
}

void zorynth::ShootWhileStoppedComponent::UpdateStop(sf::Time elapsed) {
  m_stopElapsed += elapsed;
  FireDueShots();
  if (m_stopElapsed >= m_stopDuration) {
    EndStop();
  }
}

void zorynth::ShootWhileStoppedComponent::EndStop() {
  m_isStopped = false;
  m_cooldownElapsed = sf::Time::Zero;
  if (m_movement.IsValid()) {
    m_movement.Get().SetRooted(false);
  }
}

void zorynth::ShootWhileStoppedComponent::FireDueShots() {
  while (m_firedCount < m_pattern->GetShotCount() &&
         m_pattern->ComputeShotTime(m_firedCount) <= m_stopElapsed) {
    const bool isSpecial = m_firedCount == m_specialShot;
    Launch(m_aim + m_pattern->ComputeShotAngle(m_firedCount),
           isSpecial ? m_specialProjectile : m_projectile);
    m_firedCount++;
  }
}

int zorynth::ShootWhileStoppedComponent::PickSpecialShot(
    RandomGenerator &random) {
  if (m_specialEvery <= 0 || m_stopCount % m_specialEvery != 0) {
    return NoSpecialShot;
  }
  return random.NextInt(0, m_pattern->GetShotCount() - 1);
}

void zorynth::ShootWhileStoppedComponent::Launch(
    sf::Angle aim, const AssetHandle<EntityAsset> &entity) {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(entity);
  const Handle<ProjectileComponent> projectile =
      spawned.Get().GetComponent<ProjectileComponent>();
  if (!projectile.IsValid()) {
    Fatal("ShootWhileStoppedComponent::Launch: the projectile entity needs a "
          "projectile component");
  }
  ApplyDamageStat(projectile.Get());
  projectile.Get().Launch(m_transform.Get().GetPosition(), aim);
  m_launchedCount++;
}

void zorynth::ShootWhileStoppedComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ShootWhileStoppedComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}

void zorynth::ShootWhileStoppedComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("ShootWhileStoppedComponent::SetMovement: movement owned by "
          "another entity");
  }
  m_movement = movement;
}

void zorynth::ShootWhileStoppedComponent::SetRange(float range) {
  if (range <= 0.f) {
    Fatal("ShootWhileStoppedComponent::SetRange: range must be positive");
  }
  m_range = range;
}

void zorynth::ShootWhileStoppedComponent::SetCooldown(sf::Time cooldown) {
  if (cooldown < sf::Time::Zero) {
    Fatal("ShootWhileStoppedComponent::SetCooldown: negative cooldown");
  }
  m_cooldown = cooldown;
}

void zorynth::ShootWhileStoppedComponent::SetSpecialEvery(int specialEvery) {
  if (specialEvery < 0) {
    Fatal("ShootWhileStoppedComponent::SetSpecialEvery: negative value");
  }
  m_specialEvery = specialEvery;
}

void zorynth::ShootWhileStoppedComponent::SetStopDuration(
    sf::Time stopDuration) {
  if (stopDuration <= sf::Time::Zero) {
    Fatal("ShootWhileStoppedComponent::SetStopDuration: stop duration must "
          "be positive");
  }
  m_stopDuration = stopDuration;
}

#ifdef ZORYNTH_DEBUG
void zorynth::ShootWhileStoppedComponent::DrawDebug(
    sf::RenderTarget &target) const {
  if (!m_transform.IsValid()) {
    return;
  }
  debug::DrawCircleOutline(target, m_transform.Get().GetPosition(), m_range,
                           sf::Color(255, 200, 80));
}
#endif

void zorynth::ShootWhileStoppedComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  visitor.Field("pattern", m_pattern);
  visitor.Field("projectile", m_projectile);
  visitor.Field("special_projectile", m_specialProjectile);
  int specialEvery = m_specialEvery;
  visitor.Field("special_every", specialEvery);
  SetSpecialEvery(specialEvery);
  float range = m_range;
  visitor.Field("range", range);
  SetRange(range);
  sf::Time cooldown = m_cooldown;
  visitor.Field("cooldown", cooldown);
  SetCooldown(cooldown);
  sf::Time stopDuration = m_stopDuration;
  visitor.Field("stop_duration", stopDuration);
  SetStopDuration(stopDuration);
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
}

void zorynth::ShootWhileStoppedComponent::ApplyDamageStat(
    ProjectileComponent &projectile) {
  const Handle<StatsComponent> stats =
      StatsComponent::FindAbove(GetOwner().Get());
  Damage *damage = projectile.GetDamage();
  if (stats.IsValid() && damage != nullptr) {
    damage->SetAmount(stats.Get().Apply(Stat::Damage, damage->GetAmount()));
  }
}
