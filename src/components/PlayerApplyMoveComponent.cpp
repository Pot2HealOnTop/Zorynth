#include "components/PlayerApplyMoveComponent.h"
#include "components/MovementComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/InputManager.h"

namespace {
const zorynth::ComponentRegistration<zorynth::PlayerApplyMoveComponent>
    Registration("PlayerApplyMoveComponent");
} // namespace

zorynth::PlayerApplyMoveComponent::PlayerApplyMoveComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::PlayerApplyMoveComponent::Initialize(const GameContext &) {}

void zorynth::PlayerApplyMoveComponent::Update(const GameContext &context) {
  if (!m_movement.IsValid()) {
    return;
  }
  const action::Default &actionMap = context.Input.GetActionMap();
  m_movement.Get().AddMoveInput(actionMap.Movement.GetValue());
}

void zorynth::PlayerApplyMoveComponent::CleanUp(const GameContext &) {}

void zorynth::PlayerApplyMoveComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("PlayerApplyMoveComponent::SetMovement: movement owned by another "
          "entity");
  }
  m_movement = movement;
}

void zorynth::PlayerApplyMoveComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
}
