#ifndef __DRAW_CIRCLE_SHAPE_COMPONENT
#define __DRAW_CIRCLE_SHAPE_COMPONENT

#include "core/Component.h"
#include <SFML/Graphics/CircleShape.hpp>
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class CircleShapeComponent : public Component {
public:
  CircleShapeComponent(Handle<Entity> owner, float radius, sf::Color color);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void Render(sf::RenderTarget &target) const override;
  void CleanUp(const GameContext &context) override;

  void SetPosition(sf::Vector2f position);
  sf::Vector2f GetPosition() const;

private:
  sf::CircleShape m_shape;
};
} // namespace zorynth

#endif // __DRAW_CIRCLE_SHAPE_COMPONENT
