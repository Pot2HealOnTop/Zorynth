#ifndef __PHYSICS_DEBUG_DRAW
#define __PHYSICS_DEBUG_DRAW

#include <SFML/System/Vector2.hpp>
#include <cstdint>

namespace zorynth::physics {
struct DebugColor {
  std::uint8_t R = 255;
  std::uint8_t G = 255;
  std::uint8_t B = 255;
  std::uint8_t A = 255;
};

struct DebugDrawOptions {
  bool DrawShapes = true;
  bool DrawBounds = false;
  bool DrawContacts = true;
  bool DrawGrid = false;
  bool DrawActiveRegion = true;
};

class IDebugRenderer {
public:
  virtual ~IDebugRenderer() = default;

  virtual void DrawCircle(sf::Vector2f center, float radius,
                          DebugColor color) = 0;
  virtual void DrawSegment(sf::Vector2f start, sf::Vector2f end,
                           DebugColor color) = 0;
  virtual void DrawPolygon(const sf::Vector2f *points, int pointCount,
                           DebugColor color) = 0;
  virtual void DrawPoint(sf::Vector2f position, DebugColor color) = 0;
};
} // namespace zorynth::physics

#endif // __PHYSICS_DEBUG_DRAW
