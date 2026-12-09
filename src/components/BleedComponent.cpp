#include "components/BleedComponent.h"
#include "components/HealthComponent.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/DamageEvent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

REGISTER_COMPONENT(BleedComponent);

zorynth::BleedComponent::BleedComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::BleedComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("BleedComponent::Initialize: no health to drain");
  }
}

void zorynth::BleedComponent::Update(const GameContext &context) {
  if (!IsBleeding()) {
    return;
  }
  m_remaining -= context.ElapsedTime;
  m_sinceTick += context.ElapsedTime;
  if (m_sinceTick >= m_tickInterval) {
    m_sinceTick -= m_tickInterval;
    Tick();
  }
  if (!IsBleeding()) {
    GetOwner().Get().RemoveComponent(HandleOf(*this));
  }
}

void zorynth::BleedComponent::CleanUp(const GameContext &) {
  m_remaining = sf::Time::Zero;
  m_sinceTick = sf::Time::Zero;
}

void zorynth::BleedComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("drip", m_drip);
  sf::Time duration = m_duration;
  visitor.Field("duration", duration);
  SetDuration(duration);
  sf::Time tickInterval = m_tickInterval;
  visitor.Field("tick_interval", tickInterval);
  SetTickInterval(tickInterval);
}

void zorynth::BleedComponent::Start(float damagePerTick) {
  if (damagePerTick < 0.f) {
    Fatal("BleedComponent::Start: negative damage");
  }
  if (!IsBleeding()) {
    m_sinceTick = sf::Time::Zero;
  }
  m_tickDamage.SetAmount(damagePerTick);
  m_remaining = m_duration;
}

void zorynth::BleedComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("BleedComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::BleedComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("BleedComponent::SetTransform: transform owned by another entity");
  }
  m_transform = transform;
}

void zorynth::BleedComponent::SetDuration(sf::Time duration) {
  if (duration <= sf::Time::Zero) {
    Fatal("BleedComponent::SetDuration: duration must be positive");
  }
  m_duration = duration;
}

void zorynth::BleedComponent::SetTickInterval(sf::Time tickInterval) {
  if (tickInterval <= sf::Time::Zero) {
    Fatal("BleedComponent::SetTickInterval: interval must be positive");
  }
  m_tickInterval = tickInterval;
}

void zorynth::BleedComponent::Tick() {
  SpawnDrip();
  if (m_health.IsValid()) {
    m_health.Get().TakeDamage(
        DamageEvent{m_tickDamage.GetAmount(), {}, 0.f, &m_tickDamage});
  }
}

void zorynth::BleedComponent::SpawnDrip() {
  if (!m_drip.IsValid() || !m_transform.IsValid()) {
    return;
  }
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_drip);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> burst =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !burst.IsValid()) {
    Fatal("BleedComponent::SpawnDrip: the drip entity needs a transform and "
          "a particle burst");
  }
  transform.Get().SetPosition(m_transform.Get().GetPosition());
  burst.Get().Emit({0.f, 1.f});
}
