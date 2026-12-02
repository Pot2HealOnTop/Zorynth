#include "physics/Geometry.h"
#include <algorithm>
#include <cmath>

namespace {
using zorynth::physics::Capsule;
using zorynth::physics::Circle;
using zorynth::physics::Manifold;
using zorynth::physics::Obb;
using zorynth::physics::Ray;
using zorynth::physics::RayHit;

constexpr float Epsilon = 1e-6f;
constexpr float SupportTolerance = 1e-3f;
constexpr float NoDepthYet = 3.4e38f;
constexpr int ObbVertexCount = 4;
const sf::Vector2f FallbackNormal{1.f, 0.f};
const sf::Vector2f UnitX{1.f, 0.f};
const sf::Vector2f UnitY{0.f, 1.f};

struct Interval {
  float Min = 0.f;
  float Max = 0.f;
};

struct SatResult {
  float Depth = NoDepthYet;
  sf::Vector2f Normal{};
};

struct ObbAxes {
  sf::Vector2f X{};
  sf::Vector2f Y{};
};

float Clamp01(float value) { return std::clamp(value, 0.f, 1.f); }

float SignOrPositive(float value) { return value < 0.f ? -1.f : 1.f; }

ObbAxes GetAxes(const Obb &obb) {
  return {UnitX.rotatedBy(obb.Rotation), UnitY.rotatedBy(obb.Rotation)};
}

void GetVertices(const Obb &obb, sf::Vector2f vertices[ObbVertexCount]) {
  const ObbAxes axes = GetAxes(obb);
  const sf::Vector2f x = axes.X * obb.HalfExtents.x;
  const sf::Vector2f y = axes.Y * obb.HalfExtents.y;
  vertices[0] = obb.Center - x - y;
  vertices[1] = obb.Center + x - y;
  vertices[2] = obb.Center + x + y;
  vertices[3] = obb.Center - x + y;
}

Manifold Flip(Manifold manifold) {
  manifold.Normal = -manifold.Normal;
  return manifold;
}

// Coeur commun cercle/capsule : une capsule se réduit à un disque centré sur
// le point le plus proche de son segment.
Manifold CollideDiscs(sf::Vector2f centerA, float radiusA,
                      sf::Vector2f centerB, float radiusB) {
  Manifold manifold{};
  const sf::Vector2f delta = centerB - centerA;
  const float radiusSum = radiusA + radiusB;
  const float distanceSquared = delta.lengthSquared();
  if (distanceSquared > radiusSum * radiusSum) {
    return manifold;
  }
  const float distance = std::sqrt(distanceSquared);
  manifold.IsColliding = true;
  manifold.Normal = distance > Epsilon ? delta / distance : FallbackNormal;
  manifold.Depth = radiusSum - distance;
  manifold.Point = centerA + manifold.Normal * (radiusA - manifold.Depth * 0.5f);
  return manifold;
}

Interval ProjectObb(const Obb &obb, const ObbAxes &obbAxes,
                    sf::Vector2f axis) {
  const float center = obb.Center.dot(axis);
  const float extent = obb.HalfExtents.x * std::abs(obbAxes.X.dot(axis)) +
                       obb.HalfExtents.y * std::abs(obbAxes.Y.dot(axis));
  return {center - extent, center + extent};
}

Interval ProjectCapsule(const Capsule &capsule, sf::Vector2f axis) {
  const float projectedA = capsule.A.dot(axis);
  const float projectedB = capsule.B.dot(axis);
  return {std::min(projectedA, projectedB) - capsule.Radius,
          std::max(projectedA, projectedB) + capsule.Radius};
}

// Sur chaque axe on garde la plus petite poussée qui sépare A de B ; si un
// axe n'a aucun recouvrement, les formes sont séparées (théorème SAT).
bool TestAxis(Interval a, Interval b, sf::Vector2f axis, SatResult &best) {
  const float pushAlongAxis = a.Max - b.Min;
  const float pushAgainstAxis = b.Max - a.Min;
  if (pushAlongAxis < 0.f || pushAgainstAxis < 0.f) {
    return false;
  }
  if (pushAlongAxis <= pushAgainstAxis) {
    if (pushAlongAxis < best.Depth) {
      best.Depth = pushAlongAxis;
      best.Normal = axis;
    }
  } else if (pushAgainstAxis < best.Depth) {
    best.Depth = pushAgainstAxis;
    best.Normal = -axis;
  }
  return true;
}

sf::Vector2f SupportPoint(const Obb &obb, sf::Vector2f direction) {
  sf::Vector2f vertices[ObbVertexCount];
  GetVertices(obb, vertices);
  float bestProjection = vertices[0].dot(direction);
  for (int index = 1; index < ObbVertexCount; index++) {
    bestProjection = std::max(bestProjection, vertices[index].dot(direction));
  }
  sf::Vector2f sum{};
  float count = 0.f;
  for (int index = 0; index < ObbVertexCount; index++) {
    if (vertices[index].dot(direction) >= bestProjection - SupportTolerance) {
      sum += vertices[index];
      count += 1.f;
    }
  }
  return sum / count;
}

sf::Vector2f SupportPoint(const Capsule &capsule, sf::Vector2f direction) {
  const float projectedA = capsule.A.dot(direction);
  const float projectedB = capsule.B.dot(direction);
  sf::Vector2f segmentPoint = (capsule.A + capsule.B) * 0.5f;
  if (projectedA > projectedB + SupportTolerance) {
    segmentPoint = capsule.A;
  } else if (projectedB > projectedA + SupportTolerance) {
    segmentPoint = capsule.B;
  }
  return segmentPoint + direction * capsule.Radius;
}

template <typename ShapeA>
Manifold MakeSatManifold(const ShapeA &a, const SatResult &result) {
  Manifold manifold{};
  manifold.IsColliding = true;
  manifold.Normal = result.Normal;
  manifold.Depth = result.Depth;
  manifold.Point =
      SupportPoint(a, result.Normal) - result.Normal * (result.Depth * 0.5f);
  return manifold;
}

bool IsInsideObbLocal(sf::Vector2f localPoint, sf::Vector2f halfExtents) {
  return std::abs(localPoint.x) <= halfExtents.x &&
         std::abs(localPoint.y) <= halfExtents.y;
}

RayHit MakeInsideHit(const Ray &ray) {
  RayHit hit{};
  hit.IsHit = true;
  hit.Distance = 0.f;
  hit.Point = ray.Origin;
  hit.Normal = -ray.Direction;
  return hit;
}

bool IntersectRaySegment(const Ray &ray, sf::Vector2f start, sf::Vector2f end,
                         float &distance) {
  const sf::Vector2f segment = end - start;
  const float denominator = ray.Direction.cross(segment);
  if (std::abs(denominator) < Epsilon) {
    return false;
  }
  const sf::Vector2f toStart = start - ray.Origin;
  const float rayDistance = toStart.cross(segment) / denominator;
  const float segmentRatio = toStart.cross(ray.Direction) / denominator;
  if (rayDistance < 0.f || rayDistance > ray.MaxDistance ||
      segmentRatio < 0.f || segmentRatio > 1.f) {
    return false;
  }
  distance = rayDistance;
  return true;
}

void KeepClosest(RayHit &best, const RayHit &candidate) {
  if (candidate.IsHit && (!best.IsHit || candidate.Distance < best.Distance)) {
    best = candidate;
  }
}

// Méthode des slabs sur un axe local : réduit [entry, exit] et note si cet
// axe est celui par lequel le rayon entre.
bool ClipSlab(float origin, float direction, float halfExtent, float &entry,
              float &exitDistance, bool &isEntryAxis) {
  isEntryAxis = false;
  if (std::abs(direction) < Epsilon) {
    return std::abs(origin) <= halfExtent;
  }
  float slabNear = (-halfExtent - origin) / direction;
  float slabFar = (halfExtent - origin) / direction;
  if (slabNear > slabFar) {
    std::swap(slabNear, slabFar);
  }
  if (slabNear > entry) {
    entry = slabNear;
    isEntryAxis = true;
  }
  exitDistance = std::min(exitDistance, slabFar);
  return entry <= exitDistance;
}
} // namespace

zorynth::physics::Shape zorynth::physics::MakeShape(const Circle &circle) {
  Shape shape{};
  shape.Type = ShapeType::Circle;
  shape.AsCircle = circle;
  return shape;
}

zorynth::physics::Shape zorynth::physics::MakeShape(const Capsule &capsule) {
  Shape shape{};
  shape.Type = ShapeType::Capsule;
  shape.AsCapsule = capsule;
  return shape;
}

zorynth::physics::Shape zorynth::physics::MakeShape(const Obb &obb) {
  Shape shape{};
  shape.Type = ShapeType::Obb;
  shape.AsObb = obb;
  return shape;
}

bool zorynth::physics::HasValidDimensions(const Shape &shape) {
  switch (shape.Type) {
  case ShapeType::Circle:
    return shape.AsCircle.Radius >= 0.f;
  case ShapeType::Capsule:
    return shape.AsCapsule.Radius >= 0.f;
  case ShapeType::Obb:
    return shape.AsObb.HalfExtents.x >= 0.f &&
           shape.AsObb.HalfExtents.y >= 0.f;
  }
  return false;
}

float zorynth::physics::ComputeThickness(const Shape &shape) {
  switch (shape.Type) {
  case ShapeType::Circle:
    return shape.AsCircle.Radius;
  case ShapeType::Capsule:
    return shape.AsCapsule.Radius;
  case ShapeType::Obb:
    return std::min(shape.AsObb.HalfExtents.x, shape.AsObb.HalfExtents.y);
  }
  return 0.f;
}

zorynth::physics::Shape zorynth::physics::ToWorld(const Shape &localShape,
                                                  sf::Vector2f position,
                                                  sf::Angle rotation) {
  Shape world = localShape;
  switch (localShape.Type) {
  case ShapeType::Circle:
    world.AsCircle.Center =
        position + localShape.AsCircle.Center.rotatedBy(rotation);
    break;
  case ShapeType::Capsule:
    world.AsCapsule.A = position + localShape.AsCapsule.A.rotatedBy(rotation);
    world.AsCapsule.B = position + localShape.AsCapsule.B.rotatedBy(rotation);
    break;
  case ShapeType::Obb:
    world.AsObb.Center = position + localShape.AsObb.Center.rotatedBy(rotation);
    world.AsObb.Rotation = localShape.AsObb.Rotation + rotation;
    break;
  }
  return world;
}

zorynth::physics::Aabb zorynth::physics::Merge(const Aabb &first,
                                               const Aabb &second) {
  return {{std::min(first.Min.x, second.Min.x),
           std::min(first.Min.y, second.Min.y)},
          {std::max(first.Max.x, second.Max.x),
           std::max(first.Max.y, second.Max.y)}};
}

bool zorynth::physics::Overlaps(const Aabb &first, const Aabb &second) {
  return first.Min.x <= second.Max.x && second.Min.x <= first.Max.x &&
         first.Min.y <= second.Max.y && second.Min.y <= first.Max.y;
}

bool zorynth::physics::Contains(const Aabb &aabb, sf::Vector2f point) {
  return point.x >= aabb.Min.x && point.x <= aabb.Max.x &&
         point.y >= aabb.Min.y && point.y <= aabb.Max.y;
}

zorynth::physics::Aabb zorynth::physics::Expand(const Aabb &aabb,
                                                float margin) {
  const sf::Vector2f offset{margin, margin};
  return {aabb.Min - offset, aabb.Max + offset};
}

zorynth::physics::Aabb zorynth::physics::ComputeAabb(const Circle &circle) {
  const sf::Vector2f offset{circle.Radius, circle.Radius};
  return {circle.Center - offset, circle.Center + offset};
}

zorynth::physics::Aabb zorynth::physics::ComputeAabb(const Capsule &capsule) {
  const sf::Vector2f offset{capsule.Radius, capsule.Radius};
  const sf::Vector2f lowest{std::min(capsule.A.x, capsule.B.x),
                            std::min(capsule.A.y, capsule.B.y)};
  const sf::Vector2f highest{std::max(capsule.A.x, capsule.B.x),
                             std::max(capsule.A.y, capsule.B.y)};
  return {lowest - offset, highest + offset};
}

zorynth::physics::Aabb zorynth::physics::ComputeAabb(const Obb &obb) {
  const ObbAxes axes = GetAxes(obb);
  const sf::Vector2f extent{
      std::abs(axes.X.x) * obb.HalfExtents.x +
          std::abs(axes.Y.x) * obb.HalfExtents.y,
      std::abs(axes.X.y) * obb.HalfExtents.x +
          std::abs(axes.Y.y) * obb.HalfExtents.y};
  return {obb.Center - extent, obb.Center + extent};
}

zorynth::physics::Aabb zorynth::physics::ComputeAabb(const Shape &shape) {
  switch (shape.Type) {
  case ShapeType::Circle:
    return ComputeAabb(shape.AsCircle);
  case ShapeType::Capsule:
    return ComputeAabb(shape.AsCapsule);
  case ShapeType::Obb:
    return ComputeAabb(shape.AsObb);
  }
  return {};
}

zorynth::physics::Aabb zorynth::physics::ComputeAabb(const Ray &ray) {
  return ComputeAabb(Capsule{
      ray.Origin, ray.Origin + ray.Direction * ray.MaxDistance, 0.f});
}

sf::Vector2f zorynth::physics::ClosestPointOnSegment(sf::Vector2f point,
                                                     sf::Vector2f start,
                                                     sf::Vector2f end) {
  const sf::Vector2f segment = end - start;
  const float lengthSquared = segment.lengthSquared();
  if (lengthSquared < Epsilon) {
    return start;
  }
  const float ratio = Clamp01((point - start).dot(segment) / lengthSquared);
  return start + segment * ratio;
}

// Ericson, Real-Time Collision Detection, 5.1.9 : on minimise la distance
// entre start1 + s * d1 et start2 + t * d2 avec s et t bornés à [0, 1].
zorynth::physics::SegmentClosestPoints
zorynth::physics::ClosestPointsBetweenSegments(sf::Vector2f firstStart,
                                               sf::Vector2f firstEnd,
                                               sf::Vector2f secondStart,
                                               sf::Vector2f secondEnd) {
  const sf::Vector2f firstDirection = firstEnd - firstStart;
  const sf::Vector2f secondDirection = secondEnd - secondStart;
  const sf::Vector2f startsDelta = firstStart - secondStart;
  const float firstLengthSquared = firstDirection.lengthSquared();
  const float secondLengthSquared = secondDirection.lengthSquared();
  const float secondDotDelta = secondDirection.dot(startsDelta);

  float firstRatio = 0.f;
  float secondRatio = 0.f;
  if (firstLengthSquared < Epsilon && secondLengthSquared < Epsilon) {
    return {firstStart, secondStart};
  }
  if (firstLengthSquared < Epsilon) {
    secondRatio = Clamp01(secondDotDelta / secondLengthSquared);
  } else {
    const float firstDotDelta = firstDirection.dot(startsDelta);
    if (secondLengthSquared < Epsilon) {
      firstRatio = Clamp01(-firstDotDelta / firstLengthSquared);
    } else {
      const float directionsDot = firstDirection.dot(secondDirection);
      const float denominator = firstLengthSquared * secondLengthSquared -
                                directionsDot * directionsDot;
      if (denominator > Epsilon) {
        firstRatio = Clamp01((directionsDot * secondDotDelta -
                              firstDotDelta * secondLengthSquared) /
                             denominator);
      }
      secondRatio =
          (directionsDot * firstRatio + secondDotDelta) / secondLengthSquared;
      if (secondRatio < 0.f) {
        secondRatio = 0.f;
        firstRatio = Clamp01(-firstDotDelta / firstLengthSquared);
      } else if (secondRatio > 1.f) {
        secondRatio = 1.f;
        firstRatio =
            Clamp01((directionsDot - firstDotDelta) / firstLengthSquared);
      }
    }
  }
  return {firstStart + firstDirection * firstRatio,
          secondStart + secondDirection * secondRatio};
}

float zorynth::physics::SegmentDistance(sf::Vector2f firstStart,
                                        sf::Vector2f firstEnd,
                                        sf::Vector2f secondStart,
                                        sf::Vector2f secondEnd) {
  const SegmentClosestPoints closest = ClosestPointsBetweenSegments(
      firstStart, firstEnd, secondStart, secondEnd);
  return (closest.OnSecond - closest.OnFirst).length();
}

sf::Vector2f zorynth::physics::ClosestPointOnObb(const Obb &obb,
                                                 sf::Vector2f point) {
  const sf::Vector2f local = (point - obb.Center).rotatedBy(-obb.Rotation);
  const sf::Vector2f clamped{
      std::clamp(local.x, -obb.HalfExtents.x, obb.HalfExtents.x),
      std::clamp(local.y, -obb.HalfExtents.y, obb.HalfExtents.y)};
  return obb.Center + clamped.rotatedBy(obb.Rotation);
}

void zorynth::physics::ComputeObbVertices(const Obb &obb,
                                          sf::Vector2f outVertices[4]) {
  GetVertices(obb, outVertices);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Circle &a,
                                                     const Circle &b) {
  return CollideDiscs(a.Center, a.Radius, b.Center, b.Radius);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Circle &a,
                                                     const Capsule &b) {
  const sf::Vector2f closest = ClosestPointOnSegment(a.Center, b.A, b.B);
  return CollideDiscs(a.Center, a.Radius, closest, b.Radius);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Capsule &a,
                                                     const Capsule &b) {
  const SegmentClosestPoints closest =
      ClosestPointsBetweenSegments(a.A, a.B, b.A, b.B);
  return CollideDiscs(closest.OnFirst, a.Radius, closest.OnSecond, b.Radius);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Circle &a,
                                                     const Obb &b) {
  const sf::Vector2f local = (a.Center - b.Center).rotatedBy(-b.Rotation);
  Manifold manifold{};

  if (!IsInsideObbLocal(local, b.HalfExtents)) {
    const sf::Vector2f closest = ClosestPointOnObb(b, a.Center);
    const sf::Vector2f toBox = closest - a.Center;
    const float distanceSquared = toBox.lengthSquared();
    if (distanceSquared > a.Radius * a.Radius) {
      return manifold;
    }
    const float distance = std::sqrt(distanceSquared);
    manifold.IsColliding = true;
    manifold.Normal = distance > Epsilon ? toBox / distance : FallbackNormal;
    manifold.Depth = a.Radius - distance;
    manifold.Point = closest;
    return manifold;
  }

  // Centre dans la boîte : on sort par la face la plus proche, la normale
  // pointe donc vers l'intérieur de la boîte (de A vers B).
  const float distanceToFaceX = b.HalfExtents.x - std::abs(local.x);
  const float distanceToFaceY = b.HalfExtents.y - std::abs(local.y);
  sf::Vector2f localFaceNormal{SignOrPositive(local.x), 0.f};
  float distanceToFace = distanceToFaceX;
  if (distanceToFaceY < distanceToFaceX) {
    localFaceNormal = {0.f, SignOrPositive(local.y)};
    distanceToFace = distanceToFaceY;
  }
  const sf::Vector2f faceNormal = localFaceNormal.rotatedBy(b.Rotation);
  manifold.IsColliding = true;
  manifold.Normal = -faceNormal;
  manifold.Depth = distanceToFace + a.Radius;
  manifold.Point = a.Center + faceNormal * distanceToFace;
  return manifold;
}

zorynth::physics::Manifold zorynth::physics::Collide(const Capsule &a,
                                                     const Obb &b) {
  const ObbAxes obbAxes = GetAxes(b);
  SatResult result{};

  const sf::Vector2f boxAxes[] = {obbAxes.X, obbAxes.Y};
  for (const sf::Vector2f axis : boxAxes) {
    if (!TestAxis(ProjectCapsule(a, axis), ProjectObb(b, obbAxes, axis), axis,
                  result)) {
      return {};
    }
  }

  const sf::Vector2f segment = a.B - a.A;
  if (segment.lengthSquared() > Epsilon) {
    const sf::Vector2f axis = segment.normalized().perpendicular();
    if (!TestAxis(ProjectCapsule(a, axis), ProjectObb(b, obbAxes, axis), axis,
                  result)) {
      return {};
    }
  }

  // Axes des extrémités arrondies : de chaque extrémité vers le point le plus
  // proche de la boîte (équivalent de l'axe centre/sommet en cercle-polygone).
  const sf::Vector2f endpoints[] = {a.A, a.B};
  for (const sf::Vector2f endpoint : endpoints) {
    const sf::Vector2f toBox = ClosestPointOnObb(b, endpoint) - endpoint;
    if (toBox.lengthSquared() <= Epsilon) {
      continue;
    }
    const sf::Vector2f axis = toBox.normalized();
    if (!TestAxis(ProjectCapsule(a, axis), ProjectObb(b, obbAxes, axis), axis,
                  result)) {
      return {};
    }
  }

  return MakeSatManifold(a, result);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Obb &a,
                                                     const Obb &b) {
  const ObbAxes axesA = GetAxes(a);
  const ObbAxes axesB = GetAxes(b);
  SatResult result{};

  const sf::Vector2f axes[] = {axesA.X, axesA.Y, axesB.X, axesB.Y};
  for (const sf::Vector2f axis : axes) {
    if (!TestAxis(ProjectObb(a, axesA, axis), ProjectObb(b, axesB, axis), axis,
                  result)) {
      return {};
    }
  }

  return MakeSatManifold(a, result);
}

zorynth::physics::Manifold zorynth::physics::Collide(const Shape &a,
                                                     const Shape &b) {
  switch (a.Type) {
  case ShapeType::Circle:
    switch (b.Type) {
    case ShapeType::Circle:
      return Collide(a.AsCircle, b.AsCircle);
    case ShapeType::Capsule:
      return Collide(a.AsCircle, b.AsCapsule);
    case ShapeType::Obb:
      return Collide(a.AsCircle, b.AsObb);
    }
    break;
  case ShapeType::Capsule:
    switch (b.Type) {
    case ShapeType::Circle:
      return Flip(Collide(b.AsCircle, a.AsCapsule));
    case ShapeType::Capsule:
      return Collide(a.AsCapsule, b.AsCapsule);
    case ShapeType::Obb:
      return Collide(a.AsCapsule, b.AsObb);
    }
    break;
  case ShapeType::Obb:
    switch (b.Type) {
    case ShapeType::Circle:
      return Flip(Collide(b.AsCircle, a.AsObb));
    case ShapeType::Capsule:
      return Flip(Collide(b.AsCapsule, a.AsObb));
    case ShapeType::Obb:
      return Collide(a.AsObb, b.AsObb);
    }
    break;
  }
  return {};
}

zorynth::physics::RayHit zorynth::physics::Raycast(const Ray &ray,
                                                   const Circle &circle) {
  RayHit hit{};
  const sf::Vector2f fromCenter = ray.Origin - circle.Center;
  const float alignment = fromCenter.dot(ray.Direction);
  const float distanceTerm =
      fromCenter.lengthSquared() - circle.Radius * circle.Radius;
  if (distanceTerm <= 0.f) {
    return MakeInsideHit(ray);
  }
  if (alignment > 0.f) {
    return hit;
  }
  const float discriminant = alignment * alignment - distanceTerm;
  if (discriminant < 0.f) {
    return hit;
  }
  const float distance = -alignment - std::sqrt(discriminant);
  if (distance > ray.MaxDistance) {
    return hit;
  }
  hit.IsHit = true;
  hit.Distance = distance;
  hit.Point = ray.Origin + ray.Direction * distance;
  hit.Normal = circle.Radius > Epsilon
                   ? (hit.Point - circle.Center) / circle.Radius
                   : -ray.Direction;
  return hit;
}

// Entrée dans la capsule = premier impact parmi les deux disques d'extrémité
// et les deux côtés du rectangle central.
zorynth::physics::RayHit zorynth::physics::Raycast(const Ray &ray,
                                                   const Capsule &capsule) {
  const sf::Vector2f closest =
      ClosestPointOnSegment(ray.Origin, capsule.A, capsule.B);
  if ((ray.Origin - closest).lengthSquared() <=
      capsule.Radius * capsule.Radius) {
    return MakeInsideHit(ray);
  }

  RayHit best = Raycast(ray, Circle{capsule.A, capsule.Radius});
  KeepClosest(best, Raycast(ray, Circle{capsule.B, capsule.Radius}));

  const sf::Vector2f segment = capsule.B - capsule.A;
  if (segment.lengthSquared() <= Epsilon) {
    return best;
  }
  const sf::Vector2f sideNormal = segment.normalized().perpendicular();
  const float sideSigns[] = {1.f, -1.f};
  for (const float sign : sideSigns) {
    const sf::Vector2f normal = sideNormal * sign;
    const sf::Vector2f offset = normal * capsule.Radius;
    float distance = 0.f;
    if (IntersectRaySegment(ray, capsule.A + offset, capsule.B + offset,
                            distance)) {
      RayHit sideHit{};
      sideHit.IsHit = true;
      sideHit.Distance = distance;
      sideHit.Point = ray.Origin + ray.Direction * distance;
      sideHit.Normal = normal;
      KeepClosest(best, sideHit);
    }
  }
  return best;
}

zorynth::physics::RayHit zorynth::physics::Raycast(const Ray &ray,
                                                   const Obb &obb) {
  const sf::Vector2f localOrigin =
      (ray.Origin - obb.Center).rotatedBy(-obb.Rotation);
  if (IsInsideObbLocal(localOrigin, obb.HalfExtents)) {
    return MakeInsideHit(ray);
  }
  const sf::Vector2f localDirection = ray.Direction.rotatedBy(-obb.Rotation);

  float entry = 0.f;
  float exitDistance = ray.MaxDistance;
  bool entersThroughX = false;
  bool entersThroughY = false;
  if (!ClipSlab(localOrigin.x, localDirection.x, obb.HalfExtents.x, entry,
                exitDistance, entersThroughX)) {
    return {};
  }
  if (!ClipSlab(localOrigin.y, localDirection.y, obb.HalfExtents.y, entry,
                exitDistance, entersThroughY)) {
    return {};
  }

  sf::Vector2f localNormal{};
  if (entersThroughY) {
    localNormal = {0.f, -SignOrPositive(localDirection.y)};
  } else if (entersThroughX) {
    localNormal = {-SignOrPositive(localDirection.x), 0.f};
  } else {
    return {};
  }

  RayHit hit{};
  hit.IsHit = true;
  hit.Distance = entry;
  hit.Point = ray.Origin + ray.Direction * entry;
  hit.Normal = localNormal.rotatedBy(obb.Rotation);
  return hit;
}

zorynth::physics::RayHit zorynth::physics::Raycast(const Ray &ray,
                                                   const Shape &shape) {
  switch (shape.Type) {
  case ShapeType::Circle:
    return Raycast(ray, shape.AsCircle);
  case ShapeType::Capsule:
    return Raycast(ray, shape.AsCapsule);
  case ShapeType::Obb:
    return Raycast(ray, shape.AsObb);
  }
  return {};
}
