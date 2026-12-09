#include "abilities/LightningDamage.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/PhysicsManager.h"
#include "core/PhysicsQuery.h"
#include "core/PolymorphicType.h"
#include "core/World.h"
#include "physics/CollisionChannel.h"

REGISTER_POLYMORPHIC(Damage, LightningDamage);

namespace {
sf::Vector2f PositionOf(zorynth::Entity &entity) {
  const zorynth::Handle<zorynth::Transform> transform =
      entity.GetComponent<zorynth::Transform>();
  return transform.IsValid() ? transform.Get().GetPosition() : sf::Vector2f{};
}

sf::Vector2f DirectionBetween(sf::Vector2f from, sf::Vector2f to) {
  const sf::Vector2f offset = to - from;
  return offset == sf::Vector2f{} ? sf::Vector2f{} : offset.normalized();
}
} // namespace

bool zorynth::LightningDamage::Apply(Handle<HealthComponent> health,
                                     sf::Vector2f direction) {
  if (!m_hit.Apply(health, direction)) {
    return false;
  }
  BounceAround(health.Get().GetOwner().Get());
  return true;
}

void zorynth::LightningDamage::Describe(FieldVisitor &visitor) {
  m_hit.Describe(visitor);
  visitor.Field("particles", m_particles);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
  int bounceCount = m_bounceCount;
  visitor.Field("bounces", bounceCount);
  SetBounceCount(bounceCount);
  float bounceRadius = m_bounceRadius;
  visitor.Field("bounce_radius", bounceRadius);
  SetBounceRadius(bounceRadius);
}

void zorynth::LightningDamage::SetBounceCount(int bounceCount) {
  if (bounceCount < 0 || bounceCount > MaxBounces) {
    Fatal("LightningDamage::SetBounceCount: bounce count out of range");
  }
  m_bounceCount = bounceCount;
}

void zorynth::LightningDamage::SetBounceRadius(float bounceRadius) {
  if (bounceRadius <= 0.f) {
    Fatal("LightningDamage::SetBounceRadius: radius must be positive");
  }
  m_bounceRadius = bounceRadius;
}

void zorynth::LightningDamage::BounceAround(Entity &struck) {
  const sf::Vector2f origin = PositionOf(struck);
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_channelMask;
  OverlapResult hits[MaxBounces + 1]{};
  const int count = struck.GetWorld().GetPhysics().OverlapCircle(
      origin, m_bounceRadius, filter, hits, MaxBounces + 1);
  int bounced = 0;
  for (int index = 0; index < count && bounced < m_bounceCount; index++) {
    const Handle<Entity> target = hits[index].OwnerEntity;
    if (!target.IsValid() || &target.Get() == &struck) {
      continue;
    }
    Entity &bouncedOn = target.Get();
    m_hit.Apply(bouncedOn.GetComponent<HealthComponent>(),
                DirectionBetween(origin, PositionOf(bouncedOn)));
    SpawnParticles(bouncedOn);
    bounced++;
  }
}

void zorynth::LightningDamage::SpawnParticles(Entity &target) {
  if (!m_particles.IsValid()) {
    return;
  }
  const Handle<Entity> spawned = target.GetWorld().Spawn(m_particles);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> burst =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !burst.IsValid()) {
    Fatal("LightningDamage::SpawnParticles: the particles entity needs a "
          "transform and a particle burst");
  }
  transform.Get().SetPosition(PositionOf(target));
  burst.Get().Emit({0.f, 1.f});
}
