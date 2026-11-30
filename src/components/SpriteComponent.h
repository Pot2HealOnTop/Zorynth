#ifndef __SPRITE_COMPONENT
#define __SPRITE_COMPONENT

#include "core/Component.h"
#include <SFML/Graphics/Rect.hpp>
#include <SFML/Graphics/Sprite.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class Texture;
}

namespace zorynth {
class SpriteComponent : public Component {
public:
  SpriteComponent(Handle<Entity> owner, const sf::Texture &texture);
  SpriteComponent(Handle<Entity> owner, const sf::Texture &&texture) = delete;

  SpriteComponent(Handle<Entity> owner, const sf::Texture &texture, sf::IntRect area);
  SpriteComponent(Handle<Entity> owner, const sf::Texture &&texture,
                  sf::IntRect area) = delete;

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void Render(sf::RenderTarget &target) const override;
  void CleanUp(const GameContext &context) override;

  void SetTexture(const sf::Texture &texture, sf::IntRect area);
  void SetTexture(const sf::Texture &&texture, sf::IntRect area) = delete;

  void SetPosition(sf::Vector2f position);
  sf::Vector2f GetPosition() const;

  void SetScale(sf::Vector2f scale);
  sf::Vector2f GetScale() const;

private:
  sf::Sprite m_sprite;
};
} // namespace zorynth

#endif // __SPRITE_COMPONENT
