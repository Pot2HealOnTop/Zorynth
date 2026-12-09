#include "components/DamageAuraComponent.h"
#include "components/CircleShapeComponent.h"
#include "components/HealthComponent.h"
#include "components/StatsComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "core/PhysicsQuery.h"
#include "physics/CollisionChannel.h"

REGISTER_COMPONENT(DamageAuraComponent);

namespace {
sf::Vector2f DirectionFrom(sf::Vector2f center, sf::Vector2f target) {
  const sf::Vector2f offset = target - center;
  return offset == sf::Vector2f{} ? offset : offset.normalized();
}
} // namespace

zorynth::DamageAuraComponent::DamageAuraComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DamageAuraComponent::Initialize(const GameContext &context) {
  if (!m_transform.IsValid() || !m_damage) {
    Fatal("DamageAuraComponent::Initialize: needs a transform and a damage");
  }
  m_physics = &context.Physics;
  m_elapsed = sf::Time::Zero;
  m_baseRadius = m_radius;
  m_watcher.Reset();
  RefreshShape();
}

void zorynth::DamageAuraComponent::Update(const GameContext &context) {
  ApplyRangeStat();
  m_elapsed += context.ElapsedTime;
  if (m_elapsed < m_interval) {
    return;
  }
  m_elapsed -= m_interval;
  DamageTargetsAround();
}

void zorynth::DamageAuraComponent::CleanUp(const GameContext &) {
  m_physics = nullptr;
  m_watcher.Reset();
}

void zorynth::DamageAuraComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<CircleShapeComponent> shape = m_shape;
  visitor.Field("shape", shape);
  SetShape(shape);
  visitor.Field("damage", m_damage);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
}

void zorynth::DamageAuraComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("DamageAuraComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::DamageAuraComponent::SetShape(
    Handle<CircleShapeComponent> shape) {
  if (shape.IsValid() && shape.Get().GetOwner() != GetOwner()) {
    Fatal("DamageAuraComponent::SetShape: shape owned by another entity");
  }
  m_shape = shape;
  RefreshShape();
}

void zorynth::DamageAuraComponent::SetRadius(float radius) {
  if (radius <= 0.f) {
    Fatal("DamageAuraComponent::SetRadius: radius must be positive");
  }
  m_radius = radius;
  RefreshShape();
}

void zorynth::DamageAuraComponent::SetInterval(sf::Time interval) {
  if (interval <= sf::Time::Zero) {
    Fatal("DamageAuraComponent::SetInterval: interval must be positive");
  }
  m_interval = interval;
}

void zorynth::DamageAuraComponent::DamageTargetsAround() {
  if (m_physics == nullptr) {
    return;
  }
  const sf::Vector2f center = m_transform.Get().GetPosition();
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

void zorynth::DamageAuraComponent::ApplyRangeStat() {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats != nullptr) {
    SetRadius(stats->Apply(Stat::AuraRange, m_baseRadius));
  }
}

void zorynth::DamageAuraComponent::RefreshShape() {
  if (m_shape.IsValid()) {
    m_shape.Get().SetRadius(m_radius);
  }
}
