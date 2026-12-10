#include "components/SideAnimatorComponent.h"
#include "components/AnimationComponent.h"
#include "components/MovementComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

namespace {
REGISTER_COMPONENT(SideAnimatorComponent);

void CheckSide(zorynth::SideAnimatorComponent::Side side, const char *message) {
  if (side < 0 || side >= zorynth::SideAnimatorComponent::SideCount) {
    zorynth::Fatal(message);
  }
}
} // namespace

zorynth::SideAnimatorComponent::SideAnimatorComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SideAnimatorComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  Handle<AnimationComponent> animation = m_animation;
  visitor.Field("animation", animation);
  SetAnimation(animation);
  visitor.Field("idle_right", m_idleAnimations[Right]);
  visitor.Field("idle_left", m_idleAnimations[Left]);
  visitor.Field("walk_right", m_walkAnimations[Right]);
  visitor.Field("walk_left", m_walkAnimations[Left]);
  visitor.Field("face_target", m_isFacingTarget);
}

void zorynth::SideAnimatorComponent::SetIdleAnimation(
    Side side, const AssetHandle<AnimationAsset> &animation) {
  CheckSide(side, "SideAnimatorComponent::SetIdleAnimation: invalid side");
  m_idleAnimations[side] = animation;
}

void zorynth::SideAnimatorComponent::SetWalkAnimation(
    Side side, const AssetHandle<AnimationAsset> &animation) {
  CheckSide(side, "SideAnimatorComponent::SetWalkAnimation: invalid side");
  m_walkAnimations[side] = animation;
}

void zorynth::SideAnimatorComponent::Initialize(const GameContext &) {}

void zorynth::SideAnimatorComponent::Update(const GameContext &) {
  if (!m_movement.IsValid() || !m_animation.IsValid()) {
    return;
  }
  const sf::Vector2f velocity = m_movement.Get().GetVelocity();
  const bool isWalking = velocity != sf::Vector2f{};
  UpdateSide(velocity);
  const AssetHandle<AnimationAsset> &animation =
      isWalking ? m_walkAnimations[m_side] : m_idleAnimations[m_side];
  if (animation.IsValid()) {
    m_animation.Get().Play(animation->GetValue());
  }
}

void zorynth::SideAnimatorComponent::CleanUp(const GameContext &) {}

void zorynth::SideAnimatorComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("SideAnimatorComponent::SetMovement: movement owned by another "
          "entity");
  }
  m_movement = movement;
}

void zorynth::SideAnimatorComponent::SetAnimation(
    Handle<AnimationComponent> animation) {
  if (animation.IsValid() && animation.Get().GetOwner() != GetOwner()) {
    Fatal("SideAnimatorComponent::SetAnimation: animation owned by another "
          "entity");
  }
  m_animation = animation;
}

void zorynth::SideAnimatorComponent::UpdateSide(sf::Vector2f velocity) {
  if (m_isFacingTarget && FaceTarget()) {
    return;
  }
  if (velocity.x != 0.f) {
    m_side = velocity.x > 0.f ? Right : Left;
  }
}

bool zorynth::SideAnimatorComponent::FaceTarget() {
  const Handle<Transform> transform = m_movement.Get().GetTransform();
  if (!m_target.IsValid() || !transform.IsValid()) {
    return false;
  }
  const float horizontalOffset =
      m_target.Get().GetPosition().x - transform.Get().GetPosition().x;
  if (horizontalOffset != 0.f) {
    m_side = horizontalOffset > 0.f ? Right : Left;
  }
  return true;
}
