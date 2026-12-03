#include "debug/PhysicsDebugRenderer.h"
#include "debug/DebugShapes.h"
#include <SFML/Graphics/Color.hpp>

namespace {
sf::Color ToSfmlColor(zorynth::physics::DebugColor color) {
  return {color.R, color.G, color.B, color.A};
}
} // namespace

void zorynth::debug::PhysicsDebugRenderer::DrawCircle(
    sf::Vector2f center, float radius, physics::DebugColor color) {
  DrawCircleOutline(m_target, center, radius, ToSfmlColor(color));
}

void zorynth::debug::PhysicsDebugRenderer::DrawSegment(
    sf::Vector2f start, sf::Vector2f end, physics::DebugColor color) {
  debug::DrawSegment(m_target, start, end, ToSfmlColor(color));
}

void zorynth::debug::PhysicsDebugRenderer::DrawPolygon(
    const sf::Vector2f *points, int pointCount, physics::DebugColor color) {
  DrawPolygonOutline(m_target, points, pointCount, ToSfmlColor(color));
}

void zorynth::debug::PhysicsDebugRenderer::DrawPoint(
    sf::Vector2f position, physics::DebugColor color) {
  debug::DrawPoint(m_target, position, ToSfmlColor(color));
}
