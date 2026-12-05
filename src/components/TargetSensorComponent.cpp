#include "components/TargetSensorComponent.h"
#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "physics/CollisionChannel.h"

namespace {
const zorynth::ComponentRegistration<zorynth::TargetSensorComponent>
    Registration("TargetSensorComponent");
} // namespace

zorynth::TargetSensorComponent::TargetSensorComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::TargetSensorComponent::Initialize(const GameContext &) {}

void zorynth::TargetSensorComponent::Update(const GameContext &context) {
  m_targetCount = 0;
  if (!m_transform.IsValid() || m_radius <= 0.f || m_channelMask == 0) {
    return;
  }
  CollisionQueryFilter filter{};
  filter.ChannelMask = m_channelMask;
  m_targetCount = context.Physics.OverlapCircle(GetCenter(), m_radius, filter,
                                                m_targets, MaxTargets);
}

void zorynth::TargetSensorComponent::CleanUp(const GameContext &) {
  m_targetCount = 0;
}

void zorynth::TargetSensorComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("TargetSensorComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::TargetSensorComponent::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("TargetSensorComponent::SetRadius: negative radius");
  }
  m_radius = radius;
}

sf::Vector2f zorynth::TargetSensorComponent::GetCenter() const {
  return m_transform.IsValid() ? m_transform.Get().GetPosition()
                               : sf::Vector2f{};
}

const zorynth::OverlapResult &
zorynth::TargetSensorComponent::GetTarget(int index) const {
  if (index < 0 || index >= m_targetCount) {
    Fatal("TargetSensorComponent::GetTarget: index out of range");
  }
  return m_targets[index];
}

sf::Vector2f zorynth::TargetSensorComponent::GetTargetPosition(int index) const {
  const OverlapResult &target = GetTarget(index);
  if (!target.Collider.IsValid() ||
      !target.Collider.Get().GetTransform().IsValid()) {
    return GetCenter();
  }
  return target.Collider.Get().GetTransform().Get().GetPosition();
}

int zorynth::TargetSensorComponent::FindNearest() const {
  const sf::Vector2f center = GetCenter();
  int nearest = -1;
  float nearestDistance = 0.f;
  for (int index = 0; index < m_targetCount; index++) {
    if (!m_targets[index].Collider.IsValid()) {
      continue;
    }
    const float distance = (GetTargetPosition(index) - center).lengthSquared();
    if (nearest < 0 || distance < nearestDistance) {
      nearest = index;
      nearestDistance = distance;
    }
  }
  return nearest;
}

void zorynth::TargetSensorComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
}
