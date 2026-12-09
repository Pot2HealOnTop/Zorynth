#include "components/DamageOverTimeComponent.h"
#include "components/HealthComponent.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/DamageEvent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

zorynth::DamageOverTimeComponent::DamageOverTimeComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DamageOverTimeComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("DamageOverTimeComponent::Initialize: no health to drain");
  }
}

void zorynth::DamageOverTimeComponent::Update(const GameContext &context) {
  if (!IsActive()) {
    return;
  }
  m_remaining -= context.ElapsedTime;
  m_sinceTick += context.ElapsedTime;
  if (m_sinceTick >= m_tickInterval) {
    m_sinceTick -= m_tickInterval;
    Tick();
  }
  if (!IsActive()) {
    GetOwner().Get().RemoveComponent(HandleOf(*this));
  }
}

void zorynth::DamageOverTimeComponent::CleanUp(const GameContext &) {
  m_remaining = sf::Time::Zero;
  m_sinceTick = sf::Time::Zero;
}

void zorynth::DamageOverTimeComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("particles", m_particles);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  sf::Time tickInterval = m_tickInterval;
  visitor.Field("tick_interval", tickInterval);
  SetTickInterval(tickInterval);
}

void zorynth::DamageOverTimeComponent::Start(float damagePerTick) {
  if (damagePerTick < 0.f) {
    Fatal("DamageOverTimeComponent::Start: negative damage");
  }
  if (!IsActive()) {
    m_sinceTick = sf::Time::Zero;
  }
  m_tickDamage.SetAmount(damagePerTick);
  m_remaining = m_duration;
}

void zorynth::DamageOverTimeComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("DamageOverTimeComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::DamageOverTimeComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("DamageOverTimeComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::DamageOverTimeComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("DamageOverTimeComponent::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::DamageOverTimeComponent::SetTickInterval(sf::Time tickInterval) {
  if (tickInterval <= sf::Time::Zero) {
    Fatal(
        "DamageOverTimeComponent::SetTickInterval: interval must be positive");
  }
  m_tickInterval = tickInterval;
}

void zorynth::DamageOverTimeComponent::Tick() {
  SpawnParticles();
  if (m_health.IsValid()) {
    m_health.Get().TakeDamage(
        DamageEvent{m_tickDamage.GetAmount(), {}, 0.f, &m_tickDamage});
  }
}

void zorynth::DamageOverTimeComponent::SpawnParticles() {
  if (!m_particles.IsValid() || !m_transform.IsValid()) {
    return;
  }
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_particles);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> burst =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !burst.IsValid()) {
    Fatal("DamageOverTimeComponent::SpawnParticles: the particles entity needs "
          "a transform and "
          "a particle burst");
  }
  transform.Get().SetPosition(m_transform.Get().GetPosition());
  burst.Get().Emit({0.f, 1.f});
}
