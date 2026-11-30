#include "Wizard.h"

namespace {
// First cell of the 4x4 sprite sheet, 32x32 pixels per cell.
const sf::IntRect IdleArea{{0, 0}, {32, 32}};
const sf::Vector2f Scale{3.f, 3.f};
} // namespace

zorynth::Wizard::Wizard(World &world, const sf::Texture &texture,
                        sf::Vector2f position)
    : Entity(world), m_sprite(*this, texture, IdleArea) {
  m_sprite.SetPosition(position);
  m_sprite.SetScale(Scale);
}

void zorynth::Wizard::Initialize_impl(const GameContext &) {}

void zorynth::Wizard::Update_impl(const GameContext &) {}

void zorynth::Wizard::CleanUp_impl(const GameContext &) {}

void zorynth::Wizard::RegisterComponents() { Register(m_sprite); }
