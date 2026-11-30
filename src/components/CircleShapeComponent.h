#ifndef __DRAW_CIRCLE_SHAPE_COMPONENT
#define __DRAW_CIRCLE_SHAPE_COMPONENT

#include "components/RenderableComponent.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>

namespace zorynth {
class CircleShapeComponent : public RenderableComponent {
public:
  CircleShapeComponent(Handle<Entity> owner, Handle<Transform> transform,
                       float radius, sf::Color color);

  void Update(const GameContext &context) override;

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_shape; }

private:
  sf::CircleShape m_shape;
};
} // namespace zorynth

#endif // __DRAW_CIRCLE_SHAPE_COMPONENT
