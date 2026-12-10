#include "components/SlowProjectileInAuraComponent.h"
#include "components/DamageAuraComponent.h"
#include "components/ProjectileComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(SlowProjectileInAuraComponent);

zorynth::SlowProjectileInAuraComponent::SlowProjectileInAuraComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SlowProjectileInAuraComponent::Initialize(const GameContext &) {
  if (!m_projectile.IsValid() || !m_aura.IsValid()) {
    Fatal("SlowProjectileInAuraComponent::Initialize: needs a projectile and "
          "an aura");
  }
  m_baseSpeed = m_projectile.Get().GetSpeed();
}

void zorynth::SlowProjectileInAuraComponent::Update(const GameContext &) {
  if (!m_projectile.IsValid()) {
    return;
  }
  const float speedMultiplier =
      IsAuraReachingTarget() ? m_speedMultiplier : 1.f;
  m_projectile.Get().SetSpeed(m_baseSpeed * speedMultiplier);
}

void zorynth::SlowProjectileInAuraComponent::CleanUp(const GameContext &) {
  if (m_projectile.IsValid() && m_baseSpeed > 0.f) {
    m_projectile.Get().SetSpeed(m_baseSpeed);
  }
}

void zorynth::SlowProjectileInAuraComponent::Describe(FieldVisitor &visitor) {
  Handle<ProjectileComponent> projectile = m_projectile;
  visitor.Field("projectile", projectile);
  SetProjectile(projectile);
  Handle<DamageAuraComponent> aura = m_aura;
  visitor.Field("aura", aura);
  SetAura(aura);
  float speedMultiplier = m_speedMultiplier;
  visitor.Field("speed_multiplier", speedMultiplier);
  SetSpeedMultiplier(speedMultiplier);
}

void zorynth::SlowProjectileInAuraComponent::SetProjectile(
    Handle<ProjectileComponent> projectile) {
  if (projectile.IsValid() && projectile.Get().GetOwner() != GetOwner()) {
    Fatal("SlowProjectileInAuraComponent::SetProjectile: projectile owned by "
          "another entity");
  }
  m_projectile = projectile;
}

void zorynth::SlowProjectileInAuraComponent::SetAura(
    Handle<DamageAuraComponent> aura) {
  if (aura.IsValid() && aura.Get().GetOwner() != GetOwner()) {
    Fatal("SlowProjectileInAuraComponent::SetAura: aura owned by another "
          "entity");
  }
  m_aura = aura;
}

void zorynth::SlowProjectileInAuraComponent::SetSpeedMultiplier(
    float speedMultiplier) {
  if (speedMultiplier <= 0.f) {
    Fatal("SlowProjectileInAuraComponent::SetSpeedMultiplier: multiplier "
          "must be positive");
  }
  m_speedMultiplier = speedMultiplier;
}

bool zorynth::SlowProjectileInAuraComponent::IsAuraReachingTarget() const {
  if (!m_aura.IsValid()) {
    return false;
  }
  const DamageAuraComponent &aura = m_aura.Get();
  return aura.IsActive() && aura.HasTargetAround();
}
