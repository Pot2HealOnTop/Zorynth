#include "components/SpawnParticlesOnDamagedComponent.h"
#include "components/HealthComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/DamageEvent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/ParticleManager.h"
#include "core/World.h"

REGISTER_COMPONENT(SpawnParticlesOnDamagedComponent);

zorynth::SpawnParticlesOnDamagedComponent::SpawnParticlesOnDamagedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SpawnParticlesOnDamagedComponent::Initialize(
    const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("SpawnParticlesOnDamagedComponent::Initialize: no health to listen "
          "to");
  }
  if (!m_transform.IsValid() || !m_effect.IsValid()) {
    Fatal("SpawnParticlesOnDamagedComponent::Initialize: no transform or "
          "entity to spawn");
  }
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::SpawnParticlesOnDamagedComponent::Update(const GameContext &) {}

void zorynth::SpawnParticlesOnDamagedComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::SpawnParticlesOnDamagedComponent::Describe(
    FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("effect", m_effect);
}

void zorynth::SpawnParticlesOnDamagedComponent::OnDamaged(
    Handle<HealthComponent>, const DamageEvent &event) {
  if (!m_transform.IsValid() || !m_effect.IsValid()) {
    return;
  }
  GetOwner().Get().GetWorld().GetParticles().Emit(
      m_effect, m_transform.Get().GetPosition(), event.Direction);
}

void zorynth::SpawnParticlesOnDamagedComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnParticlesOnDamagedComponent::SetHealth: health owned by "
          "another entity");
  }
  m_health = health;
}

void zorynth::SpawnParticlesOnDamagedComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnParticlesOnDamagedComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}
