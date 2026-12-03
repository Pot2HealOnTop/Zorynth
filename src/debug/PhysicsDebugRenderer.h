#ifndef __PHYSICS_DEBUG_RENDERER
#define __PHYSICS_DEBUG_RENDERER

#include "physics/PhysicsDebugDraw.h"

namespace sf {
class RenderTarget;
}

namespace zorynth::debug {
// Pont entre le debug draw abstrait de la librairie physique et SFML.
class PhysicsDebugRenderer final : public physics::IDebugRenderer {
public:
  explicit PhysicsDebugRenderer(sf::RenderTarget &target) : m_target(target) {}

  void DrawCircle(sf::Vector2f center, float radius,
                  physics::DebugColor color) override;
  void DrawSegment(sf::Vector2f start, sf::Vector2f end,
                   physics::DebugColor color) override;
  void DrawPolygon(const sf::Vector2f *points, int pointCount,
                   physics::DebugColor color) override;
  void DrawPoint(sf::Vector2f position, physics::DebugColor color) override;

private:
  sf::RenderTarget &m_target;
};
} // namespace zorynth::debug

#endif // __PHYSICS_DEBUG_RENDERER
