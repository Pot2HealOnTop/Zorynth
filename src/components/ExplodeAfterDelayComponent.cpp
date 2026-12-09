#include "components/ExplodeAfterDelayComponent.h"
#include "components/HealthComponent.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "core/PhysicsQuery.h"
#include "core/World.h"
#include "physics/CollisionChannel.h"

REGISTER_COMPONENT(ExplodeAfterDelayComponent);

namespace {
sf::Vector2f DirectionFrom(sf::Vector2f center, sf::Vector2f target) {
  const sf::Vector2f offset = target - center;
  return offset == sf::Vector2f{} ? offset : offset.normalized();
}
} // namespace

zorynth::ExplodeAfterDelayComponent::ExplodeAfterDelayComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ExplodeAfterDelayComponent::Initialize(
    const GameContext &context) {
  if (!m_transform.IsValid() || !m_damage) {
    Fatal("ExplodeAfterDelayComponent::Initialize: needs a transform and a "
          "damage");
  }
  m_physics = &context.Physics;
  m_elapsed = sf::Time::Zero;
}

void zorynth::ExplodeAfterDelayComponent::Update(const GameContext &context) {
  m_elapsed += context.ElapsedTime;
  if (m_elapsed >= m_delay) {
    Explode();
  }
}

void zorynth::ExplodeAfterDelayComponent::CleanUp(const GameContext &) {
  m_physics = nullptr;
}

void zorynth::ExplodeAfterDelayComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("damage", m_damage);
  visitor.Field("particles", m_particles);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
  sf::Time delay = m_delay;
  visitor.Field("delay", delay);
  SetDelay(delay);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
}

void zorynth::ExplodeAfterDelayComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ExplodeAfterDelayComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}

void zorynth::ExplodeAfterDelayComponent::SetDelay(sf::Time delay) {
  if (delay < sf::Time::Zero) {
    Fatal("ExplodeAfterDelayComponent::SetDelay: negative delay");
  }
  m_delay = delay;
}

void zorynth::ExplodeAfterDelayComponent::SetRadius(float radius) {
  if (radius <= 0.f) {
    Fatal("ExplodeAfterDelayComponent::SetRadius: radius must be positive");
  }
  m_radius = radius;
}

void zorynth::ExplodeAfterDelayComponent::Explode() {
  const sf::Vector2f center = m_transform.Get().GetPosition();
  DamageTargetsAround(center);
  SpawnParticles(center);
  GetOwner().Get().Destroy();
}

void zorynth::ExplodeAfterDelayComponent::DamageTargetsAround(
    sf::Vector2f center) {
  if (m_physics == nullptr) {
    return;
  }
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_channelMask;
  OverlapResult hits[MaxTargets]{};
  const int count =
      m_physics->OverlapCircle(center, m_radius, filter, hits, MaxTargets);
  for (int index = 0; index < count; index++) {
    const Handle<Entity> entity = hits[index].OwnerEntity;
    if (!entity.IsValid()) {
      continue;
    }
    const Handle<Transform> target = entity.Get().GetComponent<Transform>();
    const sf::Vector2f direction =
        target.IsValid() ? DirectionFrom(center, target.Get().GetPosition())
                         : sf::Vector2f{};
    m_damage->Apply(entity.Get().GetComponent<HealthComponent>(), direction);
  }
}

void zorynth::ExplodeAfterDelayComponent::SpawnParticles(sf::Vector2f center) {
  if (!m_particles.IsValid()) {
    return;
  }
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_particles);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> burst =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !burst.IsValid()) {
    Fatal("ExplodeAfterDelayComponent::SpawnParticles: the particles entity "
          "needs a transform and a particle burst");
  }
  transform.Get().SetPosition(center);
  burst.Get().Emit({0.f, -1.f});
}
