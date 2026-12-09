#include "components/KeepDistanceFromTargetComponent.h"
#include "components/MovementComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

REGISTER_COMPONENT(KeepDistanceFromTargetComponent);

zorynth::KeepDistanceFromTargetComponent::KeepDistanceFromTargetComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::KeepDistanceFromTargetComponent::Initialize(const GameContext &) {
}

void zorynth::KeepDistanceFromTargetComponent::Update(const GameContext &) {
  if (!m_movement.IsValid() || !m_target.IsValid()) {
    return;
  }
  MovementComponent &movement = m_movement.Get();
  const Handle<Transform> self = movement.GetTransform();
  if (!self.IsValid()) {
    return;
  }
  const sf::Vector2f toTarget =
      m_target.Get().GetPosition() - self.Get().GetPosition();
  const float distanceSquared = toTarget.lengthSquared();
  if (distanceSquared == 0.f) {
    return;
  }
  if (distanceSquared < m_minDistance * m_minDistance) {
    movement.AddMoveInput(-toTarget.normalized());
  } else if (distanceSquared > m_maxDistance * m_maxDistance) {
    movement.AddMoveInput(toTarget.normalized());
  }
}

void zorynth::KeepDistanceFromTargetComponent::CleanUp(const GameContext &) {}

void zorynth::KeepDistanceFromTargetComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("KeepDistanceFromTargetComponent::SetMovement: movement owned by "
          "another entity");
  }
  m_movement = movement;
}

void zorynth::KeepDistanceFromTargetComponent::SetTarget(
    Handle<const Transform> target) {
  m_target = target;
}

void zorynth::KeepDistanceFromTargetComponent::SetDistanceRange(
    float minDistance, float maxDistance) {
  if (minDistance < 0.f || maxDistance < minDistance) {
    Fatal("KeepDistanceFromTargetComponent::SetDistanceRange: expected 0 <= "
          "min distance <= max distance");
  }
  m_minDistance = minDistance;
  m_maxDistance = maxDistance;
}

#ifdef ZORYNTH_DEBUG
void zorynth::KeepDistanceFromTargetComponent::DrawDebug(
    sf::RenderTarget &target) const {
  if (!m_target.IsValid()) {
    return;
  }
  const sf::Vector2f center = m_target.Get().GetPosition();
  debug::DrawCircleOutline(target, center, m_minDistance,
                           sf::Color(255, 80, 80));
  debug::DrawCircleOutline(target, center, m_maxDistance,
                           sf::Color(80, 200, 255));
}
#endif

void zorynth::KeepDistanceFromTargetComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  float minDistance = m_minDistance;
  visitor.Field("min_distance", minDistance);
  float maxDistance = m_maxDistance;
  visitor.Field("max_distance", maxDistance);
  SetDistanceRange(minDistance, maxDistance);
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
}
