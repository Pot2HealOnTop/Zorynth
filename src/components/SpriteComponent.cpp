#include "components/SpriteComponent.h"
#include <utility>

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          Handle<Transform> transform,
                                          AssetHandle<TextureAsset> texture)
    : RenderableComponent(owner, transform), m_texture(std::move(texture)),
      m_sprite(m_texture->GetTexture()) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          Handle<Transform> transform,
                                          AssetHandle<TextureAsset> texture,
                                          sf::IntRect area)
    : RenderableComponent(owner, transform), m_texture(std::move(texture)),
      m_sprite(m_texture->GetTexture(), area) {
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

void zorynth::SpriteComponent::Initialize_impl(const GameContext &) {}

void zorynth::SpriteComponent::Update(const GameContext &) {}

void zorynth::SpriteComponent::CleanUp_impl(const GameContext &) {}

void zorynth::SpriteComponent::SetTexture(
    const AssetHandle<TextureAsset> &texture, sf::IntRect area) {
  if (!(texture == m_texture)) {
    m_sprite.setTexture(texture->GetTexture());
    m_texture = texture;
  }
  m_sprite.setTextureRect(area);
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

void zorynth::SpriteComponent::SetTexelSize(float texelSize) {
  m_sprite.setScale({texelSize, texelSize});
}
