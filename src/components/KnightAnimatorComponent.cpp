#include "components/KnightAnimatorComponent.h"
#include "components/AnimationComponent.h"
#include "components/MovementComponent.h"
#include "core/Fatal.h"
#include <cmath>

namespace {
const sf::Vector2i FrameSize{16, 32};
constexpr int SheetColumns = 4;
constexpr int IdleFrameCount = 2;
constexpr int WalkFrameCount = 4;
constexpr int FirstWalkCell = 8;
const sf::Time IdleHoldDuration = sf::milliseconds(900);
const sf::Time IdleBlinkDuration = sf::milliseconds(350);
const sf::Time WalkFrameDuration = sf::milliseconds(200);
const sf::Angle MinVerticalAngle = sf::degrees(80.f);

sf::Vector2i CellAt(int index) {
  return {index % SheetColumns, index / SheetColumns};
}

zorynth::Animation
MakeIdle(const zorynth::AssetHandle<zorynth::TextureAsset> &texture,
         int facing) {
  zorynth::Animation animation{};
  animation.Texture = texture;
  animation.FrameSize = FrameSize;
  animation.FirstCell = CellAt(facing * IdleFrameCount);
  animation.FrameCount = IdleFrameCount;
  animation.FrameDurations[0] = IdleHoldDuration;
  animation.FrameDurations[1] = IdleBlinkDuration;
  animation.Mode = zorynth::AnimationMode::Loop;
  return animation;
}

zorynth::Animation
MakeWalk(const zorynth::AssetHandle<zorynth::TextureAsset> &texture,
         int facing) {
  zorynth::Animation animation{};
  animation.Texture = texture;
  animation.FrameSize = FrameSize;
  animation.FirstCell = CellAt(FirstWalkCell + facing * WalkFrameCount);
  animation.FrameCount = WalkFrameCount;
  animation.FrameDuration = WalkFrameDuration;
  animation.Mode = zorynth::AnimationMode::Loop;
  return animation;
}
} // namespace

zorynth::KnightAnimatorComponent::KnightAnimatorComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::KnightAnimatorComponent::SetTexture(
    const AssetHandle<TextureAsset> &texture) {
  for (int facing = 0; facing < FacingCount; facing++) {
    m_idleAnimations[facing] = MakeIdle(texture, facing);
    m_walkAnimations[facing] = MakeWalk(texture, facing);
  }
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
  m_animation.Get().Play(isWalking ? m_walkAnimations[m_facing]
                                   : m_idleAnimations[m_facing]);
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
