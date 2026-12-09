#include "components/ParticleEmitterComponent.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

REGISTER_COMPONENT(ParticleEmitterComponent);

zorynth::ParticleEmitterComponent::ParticleEmitterComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ParticleEmitterComponent::Initialize(const GameContext &) {
  if (!m_transform.IsValid() || !m_entity.IsValid()) {
    Fatal("ParticleEmitterComponent::Initialize: needs a transform and an "
          "entity to emit");
  }
  m_sinceEmit = sf::Time::Zero;
}

void zorynth::ParticleEmitterComponent::Update(const GameContext &context) {
  m_sinceEmit += context.ElapsedTime;
  while (m_sinceEmit >= m_interval) {
    m_sinceEmit -= m_interval;
    Emit();
  }
}

void zorynth::ParticleEmitterComponent::CleanUp(const GameContext &) {
  m_sinceEmit = sf::Time::Zero;
}

void zorynth::ParticleEmitterComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("entity", m_entity);
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
  visitor.Field("direction", m_direction);
}

void zorynth::ParticleEmitterComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ParticleEmitterComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::ParticleEmitterComponent::SetInterval(sf::Time interval) {
  if (interval <= sf::Time::Zero) {
    Fatal("ParticleEmitterComponent::SetInterval: interval must be positive");
  }
  m_interval = interval;
}

void zorynth::ParticleEmitterComponent::Emit() {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_entity);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> burst =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !burst.IsValid()) {
    Fatal("ParticleEmitterComponent::Emit: the emitted entity needs a "
          "transform and a particle burst");
  }
  transform.Get().SetPosition(m_transform.Get().GetPosition());
  burst.Get().Emit(m_direction);
}
