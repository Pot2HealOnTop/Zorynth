#include "components/AnimationComponent.h"
#include "core/GameContext.h"
#include "components/SpriteComponent.h"
#include <SFML/Graphics/Texture.hpp>
#include <cassert>
#include <cmath>

namespace {
int GetFirstIndex(const zorynth::Animation &animation, int columns) {
  return animation.FirstCell.y * columns + animation.FirstCell.x;
}

bool IsValidAnimation(const zorynth::Animation &animation) {
  if (animation.Texture == nullptr || animation.FrameSize.x <= 0 ||
      animation.FrameSize.y <= 0 || animation.FrameCount <= 0 ||
      animation.FrameDuration <= sf::Time::Zero) {
    return false;
  }
  const sf::Vector2i size(animation.Texture->getSize());
  const int columns = size.x / animation.FrameSize.x;
  const int rows = size.y / animation.FrameSize.y;
  return animation.FirstCell.x >= 0 && animation.FirstCell.x < columns &&
         animation.FirstCell.y >= 0 && animation.FirstCell.y < rows &&
         animation.FrameCount <=
             columns * rows - GetFirstIndex(animation, columns);
}
} // namespace

zorynth::AnimationComponent::AnimationComponent(Entity &owner,
                                                SpriteComponent &sprite)
    : Component(owner), m_sprite(sprite) {
  assert(&sprite.GetOwner() == &owner &&
         "AnimationComponent: sprite owned by another entity");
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

  // A slow game frame can skip several animation frames at once.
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
  // A finished animation can be played back from where it stopped.
  m_isFinished = false;
}

bool zorynth::AnimationComponent::IsReversed() const { return m_isReversed; }

bool zorynth::AnimationComponent::IsPaused() const { return m_isPaused; }

bool zorynth::AnimationComponent::IsFinished() const { return m_isFinished; }

int zorynth::AnimationComponent::GetCurrentFrame() const {
  return m_step < m_animation.FrameCount ? m_step : GetCycleLength() - m_step;
}

int zorynth::AnimationComponent::GetCycleLength() const {
  // PingPong does not repeat the frames at both ends: 0 1 2 3 2 1.
  if (m_animation.Mode == AnimationMode::PingPong &&
      m_animation.FrameCount > 1) {
    return 2 * m_animation.FrameCount - 2;
  }
  return m_animation.FrameCount;
}

void zorynth::AnimationComponent::ApplyFrame() {
  const sf::Texture &texture = *m_animation.Texture;
  const sf::Vector2i size = m_animation.FrameSize;
  const int columns = static_cast<int>(texture.getSize().x) / size.x;
  const int index = GetFirstIndex(m_animation, columns) + GetCurrentFrame();
  m_sprite.SetTexture(
      texture,
      sf::IntRect({index % columns * size.x, index / columns * size.y}, size));
}
