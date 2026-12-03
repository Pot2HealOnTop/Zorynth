#include "debug/DebugShapes.h"
#include <SFML/Graphics/PrimitiveType.hpp>
#include <SFML/Graphics/RenderTarget.hpp>
#include <SFML/Graphics/Vertex.hpp>

namespace {
constexpr int CircleSegmentCount = 24;
constexpr int HalfCircleSegmentCount = CircleSegmentCount / 2;
constexpr int MaxPolygonPoints = 64;
constexpr int BoxCornerCount = 4;
constexpr float ArrowHeadLength = 6.f;
const sf::Angle ArrowHeadAngle = sf::degrees(25.f);
constexpr float PointHalfSize = 2.f;
const sf::Angle FullTurn = sf::degrees(360.f);
const sf::Angle HalfTurn = sf::degrees(180.f);
const sf::Vector2f UnitX{1.f, 0.f};

void DrawLineStrip(sf::RenderTarget &target, const sf::Vertex *vertices,
                   int vertexCount) {
  target.draw(vertices, static_cast<std::size_t>(vertexCount),
              sf::PrimitiveType::LineStrip);
}

void AppendArc(sf::Vertex *vertices, int &vertexCount, sf::Vector2f center,
               float radius, sf::Angle startAngle, sf::Angle sweep,
               int segmentCount, sf::Color color) {
  for (int index = 0; index <= segmentCount; index++) {
    const sf::Angle angle =
        startAngle + sweep * (static_cast<float>(index) /
                              static_cast<float>(segmentCount));
    vertices[vertexCount] = {center + UnitX.rotatedBy(angle) * radius, color};
    vertexCount++;
  }
}
} // namespace

void zorynth::debug::DrawSegment(sf::RenderTarget &target, sf::Vector2f start,
                                 sf::Vector2f end, sf::Color color) {
  const sf::Vertex vertices[] = {{start, color}, {end, color}};
  target.draw(vertices, 2, sf::PrimitiveType::Lines);
}

void zorynth::debug::DrawArrow(sf::RenderTarget &target, sf::Vector2f start,
                               sf::Vector2f end, sf::Color color) {
  DrawSegment(target, start, end, color);
  const sf::Vector2f direction = end - start;
  if (direction.lengthSquared() <= 0.f) {
    return;
  }
  const sf::Vector2f back = -direction.normalized() * ArrowHeadLength;
  DrawSegment(target, end, end + back.rotatedBy(ArrowHeadAngle), color);
  DrawSegment(target, end, end + back.rotatedBy(-ArrowHeadAngle), color);
}

void zorynth::debug::DrawPoint(sf::RenderTarget &target, sf::Vector2f position,
                               sf::Color color) {
  const sf::Vertex vertices[] = {
      {position + sf::Vector2f{-PointHalfSize, -PointHalfSize}, color},
      {position + sf::Vector2f{PointHalfSize, -PointHalfSize}, color},
      {position + sf::Vector2f{-PointHalfSize, PointHalfSize}, color},
      {position + sf::Vector2f{PointHalfSize, PointHalfSize}, color}};
  target.draw(vertices, 4, sf::PrimitiveType::TriangleStrip);
}

void zorynth::debug::DrawPolygonOutline(sf::RenderTarget &target,
                                        const sf::Vector2f *points,
                                        int pointCount, sf::Color color) {
  if (pointCount < 2 || pointCount > MaxPolygonPoints) {
    return;
  }
  sf::Vertex vertices[MaxPolygonPoints + 1];
  for (int index = 0; index < pointCount; index++) {
    vertices[index] = {points[index], color};
  }
  vertices[pointCount] = vertices[0];
  DrawLineStrip(target, vertices, pointCount + 1);
}

void zorynth::debug::DrawCircleOutline(sf::RenderTarget &target,
                                       sf::Vector2f center, float radius,
                                       sf::Color color) {
  sf::Vertex vertices[CircleSegmentCount + 1];
  int vertexCount = 0;
  AppendArc(vertices, vertexCount, center, radius, sf::Angle::Zero, FullTurn,
            CircleSegmentCount, color);
  DrawLineStrip(target, vertices, vertexCount);
}

// Contour fermé : demi-cercle autour de end, côté, demi-cercle autour de
// start, puis retour au premier point.
void zorynth::debug::DrawCapsuleOutline(sf::RenderTarget &target,
                                        sf::Vector2f start, sf::Vector2f end,
                                        float radius, sf::Color color) {
  const sf::Vector2f axis = end - start;
  if (axis.lengthSquared() <= 0.f) {
    DrawCircleOutline(target, start, radius, color);
    return;
  }
  const sf::Angle sideAngle = axis.normalized().perpendicular().angle();
  sf::Vertex vertices[2 * (HalfCircleSegmentCount + 1) + 1];
  int vertexCount = 0;
  AppendArc(vertices, vertexCount, end, radius, sideAngle, -HalfTurn,
            HalfCircleSegmentCount, color);
  AppendArc(vertices, vertexCount, start, radius, sideAngle - HalfTurn,
            -HalfTurn, HalfCircleSegmentCount, color);
  vertices[vertexCount] = vertices[0];
  vertexCount++;
  DrawLineStrip(target, vertices, vertexCount);
}

void zorynth::debug::DrawBoxOutline(sf::RenderTarget &target,
                                    sf::Vector2f center,
                                    sf::Vector2f halfExtents,
                                    sf::Angle rotation, sf::Color color) {
  const sf::Vector2f axisX = UnitX.rotatedBy(rotation) * halfExtents.x;
  const sf::Vector2f axisY =
      UnitX.rotatedBy(rotation).perpendicular() * halfExtents.y;
  const sf::Vector2f corners[BoxCornerCount] = {
      center - axisX - axisY, center + axisX - axisY, center + axisX + axisY,
      center - axisX + axisY};
  DrawPolygonOutline(target, corners, BoxCornerCount, color);
}
