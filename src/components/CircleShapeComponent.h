#ifndef __DRAW_CIRCLE_SHAPE_COMPONENT
#define __DRAW_CIRCLE_SHAPE_COMPONENT

#include "components/RenderableComponent.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>

namespace zorynth {
class CircleShapeComponent : public RenderableComponent {
public:
  explicit CircleShapeComponent(Handle<Entity> owner);

  void Update(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetRadius(float radius);
  void SetColor(sf::Color color);

protected:
  void Initialize_impl(const GameContext &context) override;
  void CleanUp_impl(const GameContext &context) override;

  const sf::Drawable &GetDrawable() const override { return m_shape; }
  sf::FloatRect GetDrawableBounds() const override {
    return m_shape.getGlobalBounds();
  }

private:
  sf::CircleShape m_shape;
};
} // namespace zorynth

#endif // __DRAW_CIRCLE_SHAPE_COMPONENT
