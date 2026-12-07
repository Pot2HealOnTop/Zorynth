#include "components/TargetSensorComponent.h"
#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"
#include "physics/CollisionChannel.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

REGISTER_COMPONENT(TargetSensorComponent);

zorynth::TargetSensorComponent::TargetSensorComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::TargetSensorComponent::Initialize(const GameContext &) {}

void zorynth::TargetSensorComponent::Update(const GameContext &context) {
  m_targetCount = 0;
  if (!GetCenterTransform().IsValid() || m_radius <= 0.f ||
      m_channelMask == 0) {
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

zorynth::Handle<const zorynth::Transform>
zorynth::TargetSensorComponent::GetCenterTransform() const {
  if (m_isCenteredOnParent && m_transform.IsValid()) {
    return m_transform.Get().GetParent();
  }
  return m_transform;
}

sf::Vector2f zorynth::TargetSensorComponent::GetCenter() const {
  const Handle<const Transform> center = GetCenterTransform();
  return center.IsValid() ? center.Get().GetPosition() : sf::Vector2f{};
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

#ifdef ZORYNTH_DEBUG
void zorynth::TargetSensorComponent::DrawDebug(sf::RenderTarget &target) const {
  debug::DrawCircleOutline(target, GetCenter(), m_radius, sf::Color::Yellow);
}
#endif

void zorynth::TargetSensorComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("centered_on_parent", m_isCenteredOnParent);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  visitor.Field("target_channels", m_channelMask,
                physics::CollisionChannelNames);
}
