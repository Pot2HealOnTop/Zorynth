#include "components/SpriteComponent.h"
#include <SFML/Graphics/RenderTarget.hpp>

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          const sf::Texture &texture)
    : Component(owner), m_sprite(texture) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          const sf::Texture &texture,
                                          sf::IntRect area)
    : Component(owner), m_sprite(texture, area) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

void zorynth::SpriteComponent::Initialize(const GameContext &) {}

void zorynth::SpriteComponent::Update(const GameContext &) {}

void zorynth::SpriteComponent::Render(sf::RenderTarget &target) const {
  target.draw(m_sprite);
}

void zorynth::SpriteComponent::CleanUp(const GameContext &) {}

void zorynth::SpriteComponent::SetTexture(const sf::Texture &texture,
                                          sf::IntRect area) {
  m_sprite.setTexture(texture);
  m_sprite.setTextureRect(area);
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

void zorynth::SpriteComponent::SetPosition(sf::Vector2f position) {
  m_sprite.setPosition(position);
}

sf::Vector2f zorynth::SpriteComponent::GetPosition() const {
  return m_sprite.getPosition();
}

void zorynth::SpriteComponent::SetScale(sf::Vector2f scale) {
  m_sprite.setScale(scale);
}

sf::Vector2f zorynth::SpriteComponent::GetScale() const {
  return m_sprite.getScale();
}
