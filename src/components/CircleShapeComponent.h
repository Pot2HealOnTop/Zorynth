#ifndef __DRAW_CIRCLE_SHAPE_COMPONENT
#define __DRAW_CIRCLE_SHAPE_COMPONENT

#include "components/RenderableComponent.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>

namespace zorynth {
class CircleShapeComponent : public RenderableComponent {
public:
  CircleShapeComponent(Handle<Entity> owner, float radius, sf::Color color);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

protected:
  const sf::Drawable &GetDrawable() const override { return m_shape; }
  sf::Transformable &GetTransformable() override { return m_shape; }
  const sf::Transformable &GetTransformable() const override { return m_shape; }

private:
  sf::CircleShape m_shape;
};
} // namespace zorynth

#endif // __DRAW_CIRCLE_SHAPE_COMPONENT
