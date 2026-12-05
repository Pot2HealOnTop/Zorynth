#include "components/AnimationComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "components/SpriteComponent.h"
#include <SFML/Graphics/Texture.hpp>
#include <cassert>
#include <cmath>

namespace {
const zorynth::ComponentRegistration<zorynth::AnimationComponent>
    Registration("AnimationComponent");
} // namespace

zorynth::AnimationComponent::AnimationComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::AnimationComponent::Describe(FieldVisitor &visitor) {
  Handle<SpriteComponent> sprite = m_sprite;
  visitor.Field("sprite", sprite);
  SetSprite(sprite);
  AssetHandle<AnimationAsset> animation;
  visitor.Field("animation", animation);
  if (animation.IsValid()) {
    Play(animation->GetValue());
  }
  float speed = m_speed;
  visitor.Field("speed", speed);
  SetSpeed(speed);
  bool isReversed = m_isReversed;
  visitor.Field("reversed", isReversed);
  SetReversed(isReversed);
}

void zorynth::AnimationComponent::SetSprite(Handle<SpriteComponent> sprite) {
  if (sprite.IsValid() && sprite.Get().GetOwner() != GetOwner()) {
    Fatal("AnimationComponent::SetSprite: sprite owned by another entity");
  }
  m_sprite = sprite;
  if (m_sprite.IsValid() && m_animation.Texture.IsValid()) {
    ApplyFrame();
  }
}

void zorynth::AnimationComponent::Initialize(const GameContext &) {}

void zorynth::AnimationComponent::Update(const GameContext &context) {
  if (!m_animation.Texture.IsValid() || m_isPaused || m_isFinished) {
    return;
  }

  m_elapsed += context.ElapsedTime * m_speed;
  bool hasChangedFrame = false;
  while (!m_isFinished && m_elapsed >= GetCurrentFrameDuration()) {
    m_elapsed -= GetCurrentFrameDuration();
    AdvanceStep();
    hasChangedFrame = true;
  }
  if (hasChangedFrame) {
    ApplyFrame();
  }
}

void zorynth::AnimationComponent::CleanUp(const GameContext &) {}

void zorynth::AnimationComponent::Play(const Animation &animation) {
  const bool isValid = IsValidAnimation(animation);
  assert(isValid && "AnimationComponent::Play: invalid animation");
  if (!isValid || animation == m_animation) {
    return;
  }
  m_animation = animation;
  Restart();
}

void zorynth::AnimationComponent::Restart() {
  if (!m_animation.Texture.IsValid()) {
    return;
  }
  m_step = m_isReversed ? m_animation.FrameCount - 1 : 0;
  m_elapsed = sf::Time::Zero;
  m_isPaused = false;
  m_isFinished = false;
  ApplyFrame();
}

void zorynth::AnimationComponent::Pause() { m_isPaused = true; }

void zorynth::AnimationComponent::Resume() { m_isPaused = false; }

void zorynth::AnimationComponent::SetSpeed(float speed) {
  const bool isValid = std::isfinite(speed) && speed >= 0.f;
  assert(isValid && "AnimationComponent::SetSpeed: invalid speed");
  if (isValid) {
    m_speed = speed;
  }
}

float zorynth::AnimationComponent::GetSpeed() const { return m_speed; }

void zorynth::AnimationComponent::SetReversed(bool isReversed) {
  if (m_isReversed == isReversed) {
    return;
  }
  m_isReversed = isReversed;
  m_isFinished = false;
}

bool zorynth::AnimationComponent::IsReversed() const { return m_isReversed; }

bool zorynth::AnimationComponent::IsPaused() const { return m_isPaused; }

bool zorynth::AnimationComponent::IsFinished() const { return m_isFinished; }

int zorynth::AnimationComponent::GetCurrentFrame() const {
  return m_step < m_animation.FrameCount ? m_step : GetCycleLength() - m_step;
}

bool zorynth::AnimationComponent::HasValidSettings(
    const Animation &animation) {
  const bool hasTexture = animation.Texture.IsValid();
  const bool hasFrameSize =
      animation.FrameSize.x > 0 && animation.FrameSize.y > 0;
  const bool hasFrames = animation.FrameCount > 0;
  return hasTexture && hasFrameSize && hasFrames &&
         HasValidDurations(animation);
}

bool zorynth::AnimationComponent::HasValidDurations(
    const Animation &animation) {
  if (animation.FrameDuration <= sf::Time::Zero) {
    return false;
  }
  for (int frame = 0; frame < Animation::MaxFrames; frame++) {
    if (animation.FrameDurations[frame] < sf::Time::Zero) {
      return false;
    }
  }
  return true;
}

bool zorynth::AnimationComponent::IsFirstCellInSheet(
    const Animation &animation) {
  const sf::Vector2i cell = animation.FirstCell;
  const sf::Vector2i grid = GetSheetGridSize(animation);
  const bool isColumnInSheet = cell.x >= 0 && cell.x < grid.x;
  const bool isRowInSheet = cell.y >= 0 && cell.y < grid.y;
  return isColumnInSheet && isRowInSheet;
}

bool zorynth::AnimationComponent::HasEnoughCells(const Animation &animation) {
  const sf::Vector2i grid = GetSheetGridSize(animation);
  const int cellCount = grid.x * grid.y;
  const int availableCells = cellCount - GetFirstCellIndex(animation);
  return animation.FrameCount <= availableCells;
}

bool zorynth::AnimationComponent::IsValidAnimation(
    const Animation &animation) {
  return HasValidSettings(animation) && IsFirstCellInSheet(animation) &&
         HasEnoughCells(animation);
}

sf::Vector2i zorynth::AnimationComponent::GetSheetGridSize(
    const Animation &animation) {
  const sf::Vector2i textureSize(animation.Texture->GetTexture().getSize());
  return {textureSize.x / animation.FrameSize.x,
          textureSize.y / animation.FrameSize.y};
}

int zorynth::AnimationComponent::GetFirstCellIndex(
    const Animation &animation) {
  const int columns = GetSheetGridSize(animation).x;
  return animation.FirstCell.y * columns + animation.FirstCell.x;
}

sf::Time zorynth::AnimationComponent::GetCurrentFrameDuration() const {
  return m_animation.GetFrameDuration(GetCurrentFrame());
}

void zorynth::AnimationComponent::AdvanceStep() {
  if (m_animation.Mode != AnimationMode::Once) {
    const int length = GetCycleLength();
    m_step = (m_step + (m_isReversed ? length - 1 : 1)) % length;
    return;
  }
  const int lastStep = m_isReversed ? 0 : m_animation.FrameCount - 1;
  if (m_step == lastStep) {
    m_elapsed = sf::Time::Zero;
    m_isFinished = true;
    return;
  }
  m_step += m_isReversed ? -1 : 1;
}

int zorynth::AnimationComponent::GetCycleLength() const {
  if (m_animation.Mode == AnimationMode::PingPong &&
      m_animation.FrameCount > 1) {
    return 2 * m_animation.FrameCount - 2;
  }
  return m_animation.FrameCount;
}

void zorynth::AnimationComponent::ApplyFrame() {
  if (!m_sprite.IsValid()) {
    return;
  }
  const sf::Vector2i size = m_animation.FrameSize;
  const int columns = GetSheetGridSize(m_animation).x;
  const int index = GetFirstCellIndex(m_animation) + GetCurrentFrame();
  m_sprite.Get().SetTexture(
      m_animation.Texture,
      sf::IntRect({index % columns * size.x, index / columns * size.y}, size));
}
