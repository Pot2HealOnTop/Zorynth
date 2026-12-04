#ifndef __SPRITE_COMPONENT
#define __SPRITE_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/TextureAsset.h"
#include "components/RenderableComponent.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>

namespace zorynth {
class SpriteComponent : public RenderableComponent {
public:
  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  AssetHandle<TextureAsset> texture);
  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  AssetHandle<TextureAsset> texture, sf::IntRect area);

  void Update(const GameContext &context) override;

  void SetTexture(const AssetHandle<TextureAsset> &texture, sf::IntRect area);
  const AssetHandle<TextureAsset> &GetTexture() const { return m_texture; }

  void SetTexelSize(float texelSize);

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_sprite; }

private:
  AssetHandle<TextureAsset> m_texture;
  sf::Sprite m_sprite;
};
} // namespace zorynth

#endif // __SPRITE_COMPONENT
