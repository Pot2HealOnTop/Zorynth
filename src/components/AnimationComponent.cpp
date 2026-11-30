#include "components/AnimationComponent.h"
#include "core/Fatal.h"
#include "core/GameContext.h"
#include "components/SpriteComponent.h"
#include <SFML/Graphics/Texture.hpp>
#include <cassert>
#include <cmath>

zorynth::AnimationComponent::AnimationComponent(
    Handle<Entity> owner, Handle<SpriteComponent> sprite)
    : Component(owner) {
  SetSprite(sprite);
}

void zorynth::AnimationComponent::SetSprite(Handle<SpriteComponent> sprite) {
  if (sprite.IsValid() && sprite.Get().GetOwner() != GetOwner()) {
    Fatal("AnimationComponent::SetSprite: sprite owned by another entity");
  }
  m_sprite = sprite;
  if (m_sprite.IsValid() && m_animation.Texture != nullptr) {
    ApplyFrame();
  }
}

void zorynth::AnimationComponent::Initialize(const GameContext &) {}

void zorynth::AnimationComponent::Update(const GameContext &context) {
  if (m_animation.Texture == nullptr || m_isPaused || m_isFinished) {
    return;
  }

  const float duration = m_animation.FrameDuration.asSeconds();
  m_elapsedSeconds += context.ElapsedTime.asSeconds() * m_speed;
  if (m_elapsedSeconds < duration) {
    return;
  }

  const float steps = std::floor(m_elapsedSeconds / duration);
  m_elapsedSeconds = std::fmod(m_elapsedSeconds, duration);

  if (m_animation.Mode == AnimationMode::Once) {
    const int remaining =
        m_isReversed ? m_step : m_animation.FrameCount - 1 - m_step;
    if (steps > static_cast<float>(remaining)) {
      m_step = m_isReversed ? 0 : m_animation.FrameCount - 1;
      m_elapsedSeconds = 0.f;
      m_isFinished = true;
    } else {
      m_step += m_isReversed ? -static_cast<int>(steps)
                             : static_cast<int>(steps);
    }
  } else {
    const int length = GetCycleLength();
    const int offset =
        static_cast<int>(std::fmod(steps, static_cast<float>(length)));
    m_step = (m_step + (m_isReversed ? length - offset : offset)) % length;
  }
  ApplyFrame();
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
  if (m_animation.Texture == nullptr) {
    return;
  }
  m_step = m_isReversed ? m_animation.FrameCount - 1 : 0;
  m_elapsedSeconds = 0.f;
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
  const bool hasTexture = animation.Texture != nullptr;
  const bool hasFrameSize =
      animation.FrameSize.x > 0 && animation.FrameSize.y > 0;
  const bool hasFrames = animation.FrameCount > 0;
  const bool hasDuration = animation.FrameDuration > sf::Time::Zero;
  return hasTexture && hasFrameSize && hasFrames && hasDuration;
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
  const sf::Vector2i textureSize(animation.Texture->getSize());
  return {textureSize.x / animation.FrameSize.x,
          textureSize.y / animation.FrameSize.y};
}

int zorynth::AnimationComponent::GetFirstCellIndex(
    const Animation &animation) {
  const int columns = GetSheetGridSize(animation).x;
  return animation.FirstCell.y * columns + animation.FirstCell.x;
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
  const sf::Texture &texture = *m_animation.Texture;
  const sf::Vector2i size = m_animation.FrameSize;
  const int columns = GetSheetGridSize(m_animation).x;
  const int index = GetFirstCellIndex(m_animation) + GetCurrentFrame();
  m_sprite.Get().SetTexture(
      texture,
      sf::IntRect({index % columns * size.x, index / columns * size.y}, size));
}
