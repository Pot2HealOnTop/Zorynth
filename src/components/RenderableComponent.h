#ifndef __RENDERABLE_COMPONENT
#define __RENDERABLE_COMPONENT

#include "core/Component.h"
#include <SFML/Graphics/Drawable.hpp>
#include <SFML/Graphics/RenderStates.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class Transformable;
}

namespace zorynth {
class RenderableComponent : public Component, public sf::Drawable {
public:
  explicit RenderableComponent(Handle<Entity> owner) : Component(owner) {}

  void Render(sf::RenderTarget &target) const final;

  void SetPosition(sf::Vector2f position);
  sf::Vector2f GetPosition() const;

  void SetScale(sf::Vector2f scale);
  sf::Vector2f GetScale() const;

protected:
  void draw(sf::RenderTarget &target, sf::RenderStates states) const override;

  virtual const sf::Drawable &GetDrawable() const = 0;
  virtual sf::Transformable &GetTransformable() = 0;
  virtual const sf::Transformable &GetTransformable() const = 0;
};
} // namespace zorynth

#endif // __RENDERABLE_COMPONENT
