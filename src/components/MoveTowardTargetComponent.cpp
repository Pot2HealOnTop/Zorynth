#include "components/MoveTowardTargetComponent.h"
#include "components/MovementComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

REGISTER_COMPONENT(MoveTowardTargetComponent);

zorynth::MoveTowardTargetComponent::MoveTowardTargetComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::MoveTowardTargetComponent::Initialize(const GameContext &) {}

void zorynth::MoveTowardTargetComponent::Update(const GameContext &) {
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
  if (toTarget.lengthSquared() <= m_acceptanceRadius * m_acceptanceRadius) {
    return;
  }
  movement.AddMoveInput(toTarget.normalized());
}

void zorynth::MoveTowardTargetComponent::CleanUp(const GameContext &) {}

void zorynth::MoveTowardTargetComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("MoveTowardTargetComponent::SetMovement: movement owned by another "
          "entity");
  }
  m_movement = movement;
}

void zorynth::MoveTowardTargetComponent::SetTarget(
    Handle<const Transform> target) {
  m_target = target;
}

void zorynth::MoveTowardTargetComponent::SetAcceptanceRadius(
    float acceptanceRadius) {
  if (acceptanceRadius < 0.f) {
    Fatal("MoveTowardTargetComponent::SetAcceptanceRadius: negative "
          "acceptance radius");
  }
  m_acceptanceRadius = acceptanceRadius;
}

#ifdef ZORYNTH_DEBUG
void zorynth::MoveTowardTargetComponent::DrawDebug(
    sf::RenderTarget &target) const {
  if (!m_target.IsValid()) {
    return;
  }
  debug::DrawCircleOutline(target, m_target.Get().GetPosition(),
                           m_acceptanceRadius, sf::Color(255, 160, 0));
}
#endif

void zorynth::MoveTowardTargetComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  float acceptanceRadius = m_acceptanceRadius;
  visitor.Field("acceptance_radius", acceptanceRadius);
  SetAcceptanceRadius(acceptanceRadius);
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
}
