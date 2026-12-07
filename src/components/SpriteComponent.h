#ifndef __SPRITE_COMPONENT
#define __SPRITE_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/ShaderAsset.h"
#include "assets/TextureAsset.h"
#include "components/RenderableComponent.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>

namespace zorynth {
class SpriteComponent : public RenderableComponent {
public:
  explicit SpriteComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTexture(const AssetHandle<TextureAsset> &texture);
  void SetTexture(const AssetHandle<TextureAsset> &texture, sf::IntRect area);
  const AssetHandle<TextureAsset> &GetTexture() const { return m_texture; }

  void SetTexelSize(float texelSize);

  void SetPalette(const AssetHandle<ShaderAsset> &shader,
                  const AssetHandle<TextureAsset> &palette);
  void SetPaletteRow(int row);
  void SetColor(sf::Color color) { m_sprite.setColor(color); }
  sf::Color GetColor() const { return m_sprite.getColor(); }
  int GetPaletteRow() const { return m_paletteRow; }
  int GetPaletteRowCount() const { return m_paletteRowCount; }

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

  const sf::Drawable &GetDrawable() const override { return m_sprite; }
  sf::FloatRect GetDrawableBounds() const override {
    return m_sprite.getGlobalBounds();
  }

private:
  void DescribeTexture(FieldVisitor &visitor);
  void DescribePalette(FieldVisitor &visitor);

  AssetHandle<TextureAsset> m_texture;
  sf::Sprite m_sprite;
  AssetHandle<ShaderAsset> m_paletteShader;
  AssetHandle<TextureAsset> m_palette;
  int m_paletteRow = 0;
  int m_paletteRowCount = 0;
};
} // namespace zorynth

#endif // __SPRITE_COMPONENT
