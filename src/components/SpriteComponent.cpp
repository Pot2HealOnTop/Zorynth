#include "components/SpriteComponent.h"
#include <SFML/Graphics/Image.hpp>
#include <cassert>
#include <utility>

namespace {
int CountPaletteRows(const sf::Texture &palette) {
  const sf::Image image = palette.copyToImage();
  const unsigned int height = image.getSize().y;
  int count = 0;
  while (static_cast<unsigned int>(count) < height &&
         image.getPixel({0, static_cast<unsigned int>(count)}).a > 0) {
    count++;
  }
  return count;
}
} // namespace

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          Handle<Transform> transform,
                                          AssetHandle<TextureAsset> texture)
    : RenderableComponent(owner), m_texture(std::move(texture)),
      m_sprite(m_texture->GetTexture()) {
  SetTransform(transform);
  m_sprite.setOrigin(m_sprite.getLocalBounds().getCenter());
}

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner,
                                          Handle<Transform> transform,
                                          AssetHandle<TextureAsset> texture,
                                          sf::IntRect area)
    : RenderableComponent(owner), m_texture(std::move(texture)),
      m_sprite(m_texture->GetTexture(), area) {
  SetTransform(transform);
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

void zorynth::SpriteComponent::SetPalette(
    const AssetHandle<ShaderAsset> &shader,
    const AssetHandle<TextureAsset> &palette) {
  m_paletteShader = shader;
  m_palette = palette;
  m_paletteRow = 0;
  m_paletteRowCount =
      m_palette.IsValid() ? CountPaletteRows(m_palette->GetTexture()) : 0;
}

void zorynth::SpriteComponent::SetPaletteRow(int row) {
  const bool isValid = row >= 0 && row < m_paletteRowCount;
  assert(isValid && "SpriteComponent::SetPaletteRow: invalid row");
  if (isValid) {
    m_paletteRow = row;
  }
}

void zorynth::SpriteComponent::draw(sf::RenderTarget &target,
                                    sf::RenderStates states) const {
  if (m_paletteShader.IsValid() && m_palette.IsValid()) {
    sf::Shader &shader = m_paletteShader->GetShader();
    const sf::Texture &palette = m_palette->GetTexture();
    shader.setUniform("texture", sf::Shader::CurrentTexture);
    shader.setUniform("palette", palette);
    shader.setUniform("paletteSize", sf::Glsl::Vec2(palette.getSize()));
    shader.setUniform("paletteRow", static_cast<float>(m_paletteRow));
    states.shader = &shader;
  }
  RenderableComponent::draw(target, states);
}
