#include "components/KnightAnimatorComponent.h"
#include "components/AnimationComponent.h"
#include "components/MovementComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include <cmath>

namespace {
const sf::Angle MinVerticalAngle = sf::degrees(80.f);

const zorynth::ComponentRegistration<zorynth::KnightAnimatorComponent>
    Registration("KnightAnimatorComponent");
} // namespace

zorynth::KnightAnimatorComponent::KnightAnimatorComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::KnightAnimatorComponent::Describe(FieldVisitor &visitor) {
  Handle<MovementComponent> movement = m_movement;
  visitor.Field("movement", movement);
  SetMovement(movement);
  Handle<AnimationComponent> animation = m_animation;
  visitor.Field("animation", animation);
  SetAnimation(animation);
  visitor.Field("idle_front", m_idleAnimations[Front]);
  visitor.Field("idle_back", m_idleAnimations[Back]);
  visitor.Field("idle_right", m_idleAnimations[Right]);
  visitor.Field("idle_left", m_idleAnimations[Left]);
  visitor.Field("walk_front", m_walkAnimations[Front]);
  visitor.Field("walk_back", m_walkAnimations[Back]);
  visitor.Field("walk_right", m_walkAnimations[Right]);
  visitor.Field("walk_left", m_walkAnimations[Left]);
}

void zorynth::KnightAnimatorComponent::SetIdleAnimation(
    Facing facing, const AssetHandle<AnimationAsset> &animation) {
  if (facing < 0 || facing >= FacingCount) {
    Fatal("KnightAnimatorComponent::SetIdleAnimation: invalid facing");
  }
  m_idleAnimations[facing] = animation;
}

void zorynth::KnightAnimatorComponent::SetWalkAnimation(
    Facing facing, const AssetHandle<AnimationAsset> &animation) {
  if (facing < 0 || facing >= FacingCount) {
    Fatal("KnightAnimatorComponent::SetWalkAnimation: invalid facing");
  }
  m_walkAnimations[facing] = animation;
}

void zorynth::KnightAnimatorComponent::Initialize(const GameContext &) {}

void zorynth::KnightAnimatorComponent::Update(const GameContext &) {
  if (!m_movement.IsValid() || !m_animation.IsValid()) {
    return;
  }
  const sf::Vector2f velocity = m_movement.Get().GetVelocity();
  const bool isWalking = velocity != sf::Vector2f{};
  if (isWalking) {
    m_facing = FacingOf(velocity);
  }
  const AssetHandle<AnimationAsset> &animation =
      isWalking ? m_walkAnimations[m_facing] : m_idleAnimations[m_facing];
  if (animation.IsValid()) {
    m_animation.Get().Play(animation->GetValue());
  }
}

void zorynth::KnightAnimatorComponent::CleanUp(const GameContext &) {}

void zorynth::KnightAnimatorComponent::SetMovement(
    Handle<MovementComponent> movement) {
  if (movement.IsValid() && movement.Get().GetOwner() != GetOwner()) {
    Fatal("KnightAnimatorComponent::SetMovement: movement owned by another "
          "entity");
  }
  m_movement = movement;
}

void zorynth::KnightAnimatorComponent::SetAnimation(
    Handle<AnimationComponent> animation) {
  if (animation.IsValid() && animation.Get().GetOwner() != GetOwner()) {
    Fatal("KnightAnimatorComponent::SetAnimation: animation owned by another "
          "entity");
  }
  m_animation = animation;
}

zorynth::KnightAnimatorComponent::Facing
zorynth::KnightAnimatorComponent::FacingOf(sf::Vector2f velocity) {
  const sf::Vector2f magnitude{std::abs(velocity.x), std::abs(velocity.y)};
  const bool isVertical = magnitude.angle() >= MinVerticalAngle;
  if (isVertical) {
    return velocity.y > 0.f ? Front : Back;
  }
  return velocity.x > 0.f ? Right : Left;
}
