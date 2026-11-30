#include "components/SpriteComponent.h"

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          const sf::Texture &texture)
    : RenderableComponent(owner), m_sprite(texture) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          const sf::Texture &texture,
                                          sf::IntRect area)
    : RenderableComponent(owner), m_sprite(texture, area) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

void zorynth::SpriteComponent::Initialize(const GameContext &) {}

void zorynth::SpriteComponent::Update(const GameContext &) {}

void zorynth::SpriteComponent::CleanUp(const GameContext &) {}

void zorynth::SpriteComponent::SetTexture(const sf::Texture &texture,
                                          sf::IntRect area) {
  m_sprite.setTexture(texture);
  m_sprite.setTextureRect(area);
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}
