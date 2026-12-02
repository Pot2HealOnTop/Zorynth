#ifndef __GEOMETRY
#define __GEOMETRY

#include <SFML/System/Angle.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth::physics {
struct Aabb {
  sf::Vector2f Min{};
  sf::Vector2f Max{};
};

struct Circle {
  sf::Vector2f Center{};
  float Radius = 0.f;
};

struct Capsule {
  sf::Vector2f A{};
  sf::Vector2f B{};
  float Radius = 0.f;
};

struct Obb {
  sf::Vector2f Center{};
  sf::Vector2f HalfExtents{};
  sf::Angle Rotation = sf::Angle::Zero;
};

enum class ShapeType { Circle, Capsule, Obb };

struct Shape {
  ShapeType Type = ShapeType::Circle;
  Circle AsCircle{};
  Capsule AsCapsule{};
  Obb AsObb{};
};

// Normale unitaire orientée de A vers B : pour séparer, A recule de
// -Normal * Depth et B avance de +Normal * Depth (ou une répartition des deux).
struct Manifold {
  bool IsColliding = false;
  sf::Vector2f Normal{};
  float Depth = 0.f;
  sf::Vector2f Point{};
};

struct Ray {
  sf::Vector2f Origin{};
  sf::Vector2f Direction{};
  float MaxDistance = 0.f;
};

struct RayHit {
  bool IsHit = false;
  float Distance = 0.f;
  sf::Vector2f Point{};
  sf::Vector2f Normal{};
};

struct SegmentClosestPoints {
  sf::Vector2f OnFirst{};
  sf::Vector2f OnSecond{};
};

Shape MakeShape(const Circle &circle);
Shape MakeShape(const Capsule &capsule);
Shape MakeShape(const Obb &obb);
bool HasValidDimensions(const Shape &shape);
float ComputeThickness(const Shape &shape);
Shape ToWorld(const Shape &localShape, sf::Vector2f position,
              sf::Angle rotation);

Aabb Merge(const Aabb &first, const Aabb &second);
bool Overlaps(const Aabb &first, const Aabb &second);
bool Contains(const Aabb &aabb, sf::Vector2f point);
Aabb Expand(const Aabb &aabb, float margin);

Aabb ComputeAabb(const Circle &circle);
Aabb ComputeAabb(const Capsule &capsule);
Aabb ComputeAabb(const Obb &obb);
Aabb ComputeAabb(const Shape &shape);
Aabb ComputeAabb(const Ray &ray);

sf::Vector2f ClosestPointOnSegment(sf::Vector2f point, sf::Vector2f start,
                                   sf::Vector2f end);
SegmentClosestPoints ClosestPointsBetweenSegments(sf::Vector2f firstStart,
                                                  sf::Vector2f firstEnd,
                                                  sf::Vector2f secondStart,
                                                  sf::Vector2f secondEnd);
float SegmentDistance(sf::Vector2f firstStart, sf::Vector2f firstEnd,
                      sf::Vector2f secondStart, sf::Vector2f secondEnd);
sf::Vector2f ClosestPointOnObb(const Obb &obb, sf::Vector2f point);
void ComputeObbVertices(const Obb &obb, sf::Vector2f outVertices[4]);

Manifold Collide(const Circle &a, const Circle &b);
Manifold Collide(const Circle &a, const Capsule &b);
Manifold Collide(const Capsule &a, const Capsule &b);
Manifold Collide(const Circle &a, const Obb &b);
Manifold Collide(const Capsule &a, const Obb &b);
Manifold Collide(const Obb &a, const Obb &b);
Manifold Collide(const Shape &a, const Shape &b);

// Direction du rayon supposée unitaire. Un rayon qui part de l'intérieur
// touche à distance 0 avec une normale opposée à la direction.
RayHit Raycast(const Ray &ray, const Circle &circle);
RayHit Raycast(const Ray &ray, const Capsule &capsule);
RayHit Raycast(const Ray &ray, const Obb &obb);
RayHit Raycast(const Ray &ray, const Shape &shape);
} // namespace zorynth::physics

#endif // __GEOMETRY
