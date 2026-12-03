#ifndef __SPRITE_COMPONENT
#define __SPRITE_COMPONENT

#include "components/RenderableComponent.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>

namespace sf {
class Texture;
}

namespace zorynth {
class SpriteComponent : public RenderableComponent {
public:
  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  const sf::Texture &texture);
  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  const sf::Texture &&texture) = delete;

  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  const sf::Texture &texture, sf::IntRect area);
  SpriteComponent(Handle<Entity> owner, Handle<Transform> transform,
                  const sf::Texture &&texture, sf::IntRect area) = delete;

  void Update(const GameContext &context) override;

  void SetTexture(const sf::Texture &texture, sf::IntRect area);
  void SetTexture(const sf::Texture &&texture, sf::IntRect area) = delete;

  void SetTexelSize(float texelSize);

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_sprite; }

private:
  sf::Sprite m_sprite;
};
} // namespace zorynth

#endif // __SPRITE_COMPONENT
