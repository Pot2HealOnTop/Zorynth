#ifndef __DEBUG_SHAPES
#define __DEBUG_SHAPES

#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

namespace sf {
class RenderTarget;
}

// Primitives de dessin de debug (contours fins), utilisables hors physique.
namespace zorynth::debug {
void DrawSegment(sf::RenderTarget &target, sf::Vector2f start, sf::Vector2f end,
                 sf::Color color);
void DrawArrow(sf::RenderTarget &target, sf::Vector2f start, sf::Vector2f end,
               sf::Color color);
void DrawPoint(sf::RenderTarget &target, sf::Vector2f position,
               sf::Color color);
void DrawPolygonOutline(sf::RenderTarget &target, const sf::Vector2f *points,
                        int pointCount, sf::Color color);
void DrawCircleOutline(sf::RenderTarget &target, sf::Vector2f center,
                       float radius, sf::Color color);
void DrawCapsuleOutline(sf::RenderTarget &target, sf::Vector2f start,
                        sf::Vector2f end, float radius, sf::Color color);
void DrawBoxOutline(sf::RenderTarget &target, sf::Vector2f center,
                    sf::Vector2f halfExtents, sf::Angle rotation,
                    sf::Color color);
} // namespace zorynth::debug

#endif // __DEBUG_SHAPES
