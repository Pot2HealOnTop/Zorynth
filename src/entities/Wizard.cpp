#include "entities/Wizard.h"

namespace {
const sf::Vector2i FrameSize{32, 32};
const sf::Vector2f Scale{3.f, 3.f};

// Third row of the 4x4 sprite sheet: the wizard walks to the right.
zorynth::Animation MakeWalkRight(const sf::Texture &texture) {
  zorynth::Animation animation{};
  animation.Texture = &texture;
  animation.FrameSize = FrameSize;
  animation.FirstCell = {0, 2};
  animation.FrameCount = 4;
  animation.FrameDuration = sf::milliseconds(150);
  animation.Mode = zorynth::AnimationMode::Loop;
  return animation;
}
} // namespace

zorynth::Wizard::Wizard(World &world, const sf::Texture &texture,
                        sf::Vector2f position)
    : Entity(world), m_sprite(*this, texture),
      m_animation(*this, m_sprite) {
  m_sprite.SetPosition(position);
  m_sprite.SetScale(Scale);
  m_animation.Play(MakeWalkRight(texture));
}

void zorynth::Wizard::Initialize_impl(const GameContext &) {}

void zorynth::Wizard::Update_impl(const GameContext &) {}

void zorynth::Wizard::CleanUp_impl(const GameContext &) {}

void zorynth::Wizard::RegisterComponents() {
  Register(m_sprite);
  Register(m_animation);
}
