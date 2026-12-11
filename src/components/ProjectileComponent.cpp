#include "components/ProjectileComponent.h"
#include "components/HealthComponent.h"
#include "components/ParticleEmitterComponent.h"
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

REGISTER_COMPONENT(ProjectileComponent);

namespace {
void CheckPositive(float value, const char *message) {
  if (value <= 0.f) {
    zorynth::Fatal(message);
  }
}
} // namespace

zorynth::ProjectileComponent::ProjectileComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ProjectileComponent::Initialize(const GameContext &context) {
  if (!m_transform.IsValid() || !m_damage) {
    Fatal("ProjectileComponent::Initialize: needs a transform and a damage");
  }
  m_physics = &context.Physics;
}

void zorynth::ProjectileComponent::Update(const GameContext &context) {
  const float step = m_speed * context.ElapsedTime.asSeconds();
  Transform &transform = m_transform.Get();
  transform.SetPosition(transform.GetPosition() + m_direction * step);
  m_travelled += step;
  const bool isSpent = HitOverlappingTargets();
  if (isSpent || m_travelled >= m_distance) {
    End();
  }
}

void zorynth::ProjectileComponent::CleanUp(const GameContext &) {
  m_physics = nullptr;
  m_travelled = 0.f;
  m_hitCount = 0;
}

void zorynth::ProjectileComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("damage", m_damage);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
  float speed = m_speed;
  visitor.Field("speed", speed);
  SetSpeed(speed);
  float distance = m_distance;
  visitor.Field("distance", distance);
  SetDistance(distance);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  int pierce = m_pierce;
  visitor.Field("pierce", pierce);
  SetPierce(pierce);
  visitor.Field("spawn_on_end", m_spawnOnEnd);
}

void zorynth::ProjectileComponent::Launch(sf::Vector2f from,
                                          sf::Angle direction) {
  m_direction = sf::Vector2f{1.f, direction};
  m_travelled = 0.f;
  m_hitCount = 0;
  m_transform.Get().SetPosition(from);
  const Handle<ParticleEmitterComponent> emitter =
      GetOwner().Get().GetComponent<ParticleEmitterComponent>();
  if (emitter.IsValid()) {
    emitter.Get().SetDirection(-m_direction);
  }
}

void zorynth::ProjectileComponent::Redirect(sf::Angle direction) {
  if (!m_transform.IsValid()) {
    Fatal("ProjectileComponent::Redirect: no transform");
  }
  Launch(m_transform.Get().GetPosition(), direction);
}

void zorynth::ProjectileComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("ProjectileComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::ProjectileComponent::SetSpeed(float speed) {
  CheckPositive(speed, "ProjectileComponent::SetSpeed: speed must be positive");
  m_speed = speed;
}

void zorynth::ProjectileComponent::SetDistance(float distance) {
  CheckPositive(distance,
                "ProjectileComponent::SetDistance: distance must be positive");
  m_distance = distance;
}

void zorynth::ProjectileComponent::SetRadius(float radius) {
  CheckPositive(radius,
                "ProjectileComponent::SetRadius: radius must be positive");
  m_radius = radius;
}

void zorynth::ProjectileComponent::SetPierce(int pierce) {
  if (pierce < 0 || pierce >= MaxHits) {
    Fatal("ProjectileComponent::SetPierce: pierce out of range");
  }
  m_pierce = pierce;
}

bool zorynth::ProjectileComponent::HitOverlappingTargets() {
  if (m_physics == nullptr) {
    return false;
  }
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_channelMask;
  OverlapResult hits[MaxHits]{};
  const int count = m_physics->OverlapCircle(m_transform.Get().GetPosition(),
                                             m_radius, filter, hits, MaxHits);
  for (int index = 0; index < count; index++) {
    const Handle<Entity> entity = hits[index].OwnerEntity;
    if (!entity.IsValid() || HasHit(entity)) {
      continue;
    }
    m_hits[m_hitCount] = entity;
    m_hitCount++;
    m_damage->Apply(entity.Get().GetComponent<HealthComponent>(), m_direction);
    if (m_hitCount > m_pierce) {
      return true;
    }
  }
  return false;
}

bool zorynth::ProjectileComponent::HasHit(Handle<Entity> entity) const {
  for (int index = 0; index < m_hitCount; index++) {
    if (m_hits[index] == entity) {
      return true;
    }
  }
  return false;
}

void zorynth::ProjectileComponent::End() {
  SpawnAtEnd();
  GetOwner().Get().Destroy();
}

void zorynth::ProjectileComponent::SpawnAtEnd() {
  if (!m_spawnOnEnd.IsValid()) {
    return;
  }
  const Handle<Entity> spawned =
      GetOwner().Get().GetWorld().Spawn(m_spawnOnEnd);
  const Handle<Transform> spawnedTransform =
      spawned.Get().GetComponent<Transform>();
  if (!spawnedTransform.IsValid()) {
    Fatal("ProjectileComponent::SpawnAtEnd: the spawned entity has no "
          "transform to place");
  }
  spawnedTransform.Get().SetPosition(m_transform.Get().GetPosition());
}
