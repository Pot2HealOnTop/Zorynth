#include "abilities/LightningDamage.h"
#include "components/ParticleBurstComponent.h"
#include "components/Transform.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/PhysicsManager.h"
#include "core/PhysicsQuery.h"
#include "core/PolymorphicType.h"
#include "core/RandomGenerator.h"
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
  visitor.Field("arc", m_arc);
  float arcSpacing = m_arcSpacing;
  visitor.Field("arc_spacing", arcSpacing);
  SetArcSpacing(arcSpacing);
  float arcJitter = m_arcJitter;
  visitor.Field("arc_jitter", arcJitter);
  SetArcJitter(arcJitter);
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

void zorynth::LightningDamage::SetArcSpacing(float arcSpacing) {
  if (arcSpacing <= 0.f) {
    Fatal("LightningDamage::SetArcSpacing: spacing must be positive");
  }
  m_arcSpacing = arcSpacing;
}

void zorynth::LightningDamage::SetArcJitter(float arcJitter) {
  if (arcJitter < 0.f) {
    Fatal("LightningDamage::SetArcJitter: negative jitter");
  }
  m_arcJitter = arcJitter;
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
    SpawnArc(struck.GetWorld(), origin, PositionOf(bouncedOn));
    SpawnParticles(bouncedOn);
    bounced++;
  }
}

void zorynth::LightningDamage::SpawnParticles(Entity &target) {
  if (m_particles.IsValid()) {
    SpawnBurst(target.GetWorld(), m_particles, PositionOf(target));
  }
}

void zorynth::LightningDamage::SpawnArc(World &world, sf::Vector2f from,
                                        sf::Vector2f to) {
  const sf::Vector2f offset = to - from;
  if (!m_arc.IsValid() || offset == sf::Vector2f{}) {
    return;
  }
  const sf::Vector2f normal = offset.normalized().perpendicular();
  int stepCount = static_cast<int>(offset.length() / m_arcSpacing) + 1;
  stepCount = stepCount > MaxArcSteps ? MaxArcSteps : stepCount;
  RandomGenerator &random = world.GetRandom();
  for (int step = 0; step <= stepCount; step++) {
    const bool isEndpoint = step == 0 || step == stepCount;
    const float jitter =
        isEndpoint ? 0.f : random.NextFloat(-m_arcJitter, m_arcJitter);
    const float progress =
        static_cast<float>(step) / static_cast<float>(stepCount);
    SpawnBurst(world, m_arc, from + offset * progress + normal * jitter);
  }
}

void zorynth::LightningDamage::SpawnBurst(World &world,
                                          const AssetHandle<EntityAsset> &burst,
                                          sf::Vector2f position) {
  const Handle<Entity> spawned = world.Spawn(burst);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  const Handle<ParticleBurstComponent> particles =
      spawned.Get().GetComponent<ParticleBurstComponent>();
  if (!transform.IsValid() || !particles.IsValid()) {
    Fatal("LightningDamage::SpawnBurst: the particles entity needs a "
          "transform and a particle burst");
  }
  transform.Get().SetPosition(position);
  particles.Get().Emit({0.f, 1.f});
}
