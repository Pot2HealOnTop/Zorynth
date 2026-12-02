#include "physics/PhysicsError.h"
#include "physics/PhysicsScene.h"

namespace {
constexpr float MinDirectionLength = 1e-6f;

zorynth::physics::Ray MakeRay(sf::Vector2f origin, sf::Vector2f direction,
                              float maxDistance) {
  if (direction.lengthSquared() < MinDirectionLength) {
    zorynth::physics::ReportError("PhysicsScene: raycast direction is zero");
  }
  if (maxDistance < 0.f) {
    zorynth::physics::ReportError("PhysicsScene: negative raycast distance");
  }
  return {origin, direction.normalized(), maxDistance};
}
} // namespace

bool zorynth::physics::PhysicsScene::Raycast(sf::Vector2f origin,
                                             sf::Vector2f direction,
                                             float maxDistance,
                                             const QueryFilter &filter,
                                             RaycastHit &outHit) {
  CheckNotStepping();
  const Ray ray = MakeRay(origin, direction, maxDistance);
  const int candidateCount =
      CollectQueryCandidates(ComputeAabb(ray), filter, m_queryBuffer);

  bool hasHit = false;
  for (int index = 0; index < candidateCount; index++) {
    const std::uint32_t slot = m_queryBuffer[index];
    const RayHit hit = physics::Raycast(ray, m_worldShapes[slot]);
    if (!hit.IsHit || (hasHit && hit.Distance >= outHit.Distance)) {
      continue;
    }
    hasHit = true;
    outHit.Body = MakeBodyId(slot);
    outHit.UserData = m_userData[slot];
    outHit.Point = hit.Point;
    outHit.Normal = hit.Normal;
    outHit.Distance = hit.Distance;
  }
  return hasHit;
}

int zorynth::physics::PhysicsScene::RaycastAll(sf::Vector2f origin,
                                               sf::Vector2f direction,
                                               float maxDistance,
                                               const QueryFilter &filter,
                                               RaycastHit *outHits,
                                               int capacity) {
  CheckNotStepping();
  const Ray ray = MakeRay(origin, direction, maxDistance);
  const int candidateCount =
      CollectQueryCandidates(ComputeAabb(ray), filter, m_queryBuffer);

  int hitCount = 0;
  for (int index = 0; index < candidateCount; index++) {
    const std::uint32_t slot = m_queryBuffer[index];
    const RayHit hit = physics::Raycast(ray, m_worldShapes[slot]);
    if (!hit.IsHit) {
      continue;
    }
    // Insertion triée par distance ; au-delà de la capacité on garde les
    // impacts les plus proches.
    int position = hitCount < capacity ? hitCount : capacity;
    while (position > 0 && outHits[position - 1].Distance > hit.Distance) {
      if (position < capacity) {
        outHits[position] = outHits[position - 1];
      }
      position--;
    }
    if (position >= capacity) {
      continue;
    }
    outHits[position] = {MakeBodyId(slot), m_userData[slot], hit.Point,
                         hit.Normal, hit.Distance};
    if (hitCount < capacity) {
      hitCount++;
    }
  }
  return hitCount;
}

int zorynth::physics::PhysicsScene::OverlapCircle(sf::Vector2f center,
                                                  float radius,
                                                  const QueryFilter &filter,
                                                  OverlapHit *outHits,
                                                  int capacity) {
  if (radius < 0.f) {
    ReportError("PhysicsScene::OverlapCircle: negative radius");
  }
  return CollectOverlaps(MakeShape(Circle{center, radius}), filter, outHits,
                         capacity);
}

int zorynth::physics::PhysicsScene::OverlapBox(sf::Vector2f center,
                                               sf::Vector2f halfExtents,
                                               sf::Angle rotation,
                                               const QueryFilter &filter,
                                               OverlapHit *outHits,
                                               int capacity) {
  if (halfExtents.x < 0.f || halfExtents.y < 0.f) {
    ReportError("PhysicsScene::OverlapBox: negative half extents");
  }
  return CollectOverlaps(MakeShape(Obb{center, halfExtents, rotation}), filter,
                         outHits, capacity);
}

int zorynth::physics::PhysicsScene::CollectOverlaps(const Shape &queryShape,
                                                    const QueryFilter &filter,
                                                    OverlapHit *outHits,
                                                    int capacity) {
  CheckNotStepping();
  const int candidateCount =
      CollectQueryCandidates(ComputeAabb(queryShape), filter, m_queryBuffer);
  int hitCount = 0;
  for (int index = 0; index < candidateCount && hitCount < capacity; index++) {
    const std::uint32_t slot = m_queryBuffer[index];
    if (Collide(queryShape, m_worldShapes[slot]).IsColliding) {
      outHits[hitCount] = {MakeBodyId(slot), m_userData[slot]};
      hitCount++;
    }
  }
  return hitCount;
}

bool zorynth::physics::PhysicsScene::PassesFilter(
    std::uint32_t slot, const QueryFilter &filter) const {
  if (!m_isEnabled[slot] ||
      (filter.ChannelMask & ToMask(m_profiles[slot].Channel)) == 0) {
    return false;
  }
  if (m_isTrigger[slot] && !filter.IncludeTriggers) {
    return false;
  }
  if (m_isSleeping[slot] && !filter.IncludeSleeping) {
    return false;
  }
  return !(MakeBodyId(slot) == filter.IgnoredBody);
}

// Statiques via leur grille ; mobiles parcourus directement (au plus quelques
// centaines) car la grille dynamique date du dernier pas et ignore les
// bodies endormis ou téléportés depuis.
int zorynth::physics::PhysicsScene::CollectQueryCandidates(
    const Aabb &bounds, const QueryFilter &filter, std::uint32_t *outSlots) {
  RefreshStaticGrid();
  const int staticCount =
      m_staticGrid.Query(bounds, outSlots, static_cast<int>(MaxBodies));
  int count = 0;
  for (int index = 0; index < staticCount; index++) {
    const std::uint32_t slot = outSlots[index];
    if (Overlaps(bounds, m_bounds[slot]) && PassesFilter(slot, filter)) {
      outSlots[count] = slot;
      count++;
    }
  }
  for (int index = 0; index < m_movableCount; index++) {
    const std::uint32_t slot = m_movableSlots[index];
    if (Overlaps(bounds, m_bounds[slot]) && PassesFilter(slot, filter)) {
      outSlots[count] = slot;
      count++;
    }
  }
  return count;
}
