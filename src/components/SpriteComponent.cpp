#include "components/SpriteComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include <SFML/Graphics/Image.hpp>
#include <cassert>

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

const sf::Texture &EmptyTexture() {
  static const sf::Texture texture;
  return texture;
}

const zorynth::ComponentRegistration<zorynth::SpriteComponent>
    Registration("SpriteComponent");
} // namespace

zorynth::SpriteComponent::SpriteComponent(Handle<Entity> owner)
    : RenderableComponent(owner), m_sprite(EmptyTexture()) {}

void zorynth::SpriteComponent::Initialize_impl(const GameContext &) {}

void zorynth::SpriteComponent::Update(const GameContext &) {}

void zorynth::SpriteComponent::CleanUp_impl(const GameContext &) {}

void zorynth::SpriteComponent::Describe(FieldVisitor &visitor) {
  RenderableComponent::Describe(visitor);
  DescribeTexture(visitor);
  float texelSize = m_sprite.getScale().x;
  visitor.Field("texel_size", texelSize);
  SetTexelSize(texelSize);
  DescribePalette(visitor);
}

void zorynth::SpriteComponent::DescribeTexture(FieldVisitor &visitor) {
  AssetHandle<TextureAsset> texture = m_texture;
  sf::IntRect area = m_sprite.getTextureRect();
  visitor.Field("texture", texture);
  visitor.Field("area", area);
  if (!texture.IsValid()) {
    return;
  }
  const bool isFullTexture = area.size == sf::Vector2i{};
  if (isFullTexture) {
    SetTexture(texture);
  } else {
    SetTexture(texture, area);
  }
}

void zorynth::SpriteComponent::DescribePalette(FieldVisitor &visitor) {
  AssetHandle<ShaderAsset> paletteShader = m_paletteShader;
  AssetHandle<TextureAsset> palette = m_palette;
  visitor.Field("palette_shader", paletteShader);
  visitor.Field("palette", palette);
  if (!(paletteShader == m_paletteShader) || !(palette == m_palette)) {
    SetPalette(paletteShader, palette);
  }
  int paletteRow = m_paletteRow;
  visitor.Field("palette_row", paletteRow);
  if (paletteRow != m_paletteRow) {
    SetPaletteRow(paletteRow);
  }
}

void zorynth::SpriteComponent::SetTexture(
    const AssetHandle<TextureAsset> &texture) {
  if (!texture.IsValid()) {
    Fatal("SpriteComponent::SetTexture: invalid texture");
  }
  const sf::Vector2i size(texture->GetTexture().getSize());
  SetTexture(texture, sf::IntRect({0, 0}, size));
}

void zorynth::SpriteComponent::SetTexture(
    const AssetHandle<TextureAsset> &texture, sf::IntRect area) {
  if (!texture.IsValid()) {
    Fatal("SpriteComponent::SetTexture: invalid texture");
  }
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
