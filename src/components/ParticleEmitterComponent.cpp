#include "components/ParticleEmitterComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/ParticleManager.h"
#include "core/World.h"

REGISTER_COMPONENT(ParticleEmitterComponent);

zorynth::ParticleEmitterComponent::ParticleEmitterComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ParticleEmitterComponent::Initialize(const GameContext &) {
  if (!m_transform.IsValid() || !m_effect.IsValid()) {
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
  visitor.Field("effect", m_effect);
  visitor.Field("core", m_core);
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
  ParticleManager &particles = GetOwner().Get().GetWorld().GetParticles();
  const sf::Vector2f position = m_transform.Get().GetPosition();
  particles.Emit(m_effect, position, m_direction);
  if (m_core.IsValid()) {
    particles.Emit(m_core, position, m_direction);
  }
}
