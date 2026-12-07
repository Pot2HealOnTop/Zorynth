#ifndef __PHYSICS_MANAGER
#define __PHYSICS_MANAGER

#include "core/CollisionEvent.h"
#include "core/Handle.h"
#include "core/PhysicsQuery.h"
#include "core/ZObject.h"
#include "physics/PhysicsScene.h"
#include <SFML/System/Time.hpp>
#include <cstddef>
#include <cstdint>

namespace sf {
class RenderTarget;
}

namespace zorynth {
class ColliderComponent;

class PhysicsManager {
public:
  static constexpr std::size_t MaxMovableColliders =
      physics::PhysicsScene::MaxMovableBodies;
  static constexpr std::size_t MaxStaticColliders =
      physics::PhysicsScene::MaxStaticBodies;
  static constexpr int MaxQueryResults = 256;

  PhysicsManager();
  PhysicsManager(const PhysicsManager &) = delete;
  PhysicsManager(PhysicsManager &&) = delete;
  PhysicsManager &operator=(const PhysicsManager &) = delete;
  PhysicsManager &operator=(PhysicsManager &&) = delete;
  ~PhysicsManager() = default;

  void Register(Handle<ColliderComponent> collider);
  void Unregister(Handle<ColliderComponent> collider);

  // Le listener doit implémenter ICollisionListener. Abonnements et
  // désabonnements sont autorisés pendant un dispatch.
  void Subscribe(Handle<ColliderComponent> collider, Handle<ZObject> listener);
  void Unsubscribe(Handle<ColliderComponent> collider,
                   Handle<ZObject> listener);

  // Requêtes synchrones, interdites pendant Step. Les résultats sont écrits
  // dans le buffer de l'appelant (au plus MaxQueryResults).
  bool Raycast(sf::Vector2f origin, sf::Vector2f direction, float maxDistance,
               const CollisionQueryFilter &filter, RaycastResult &outResult);
  int RaycastAll(sf::Vector2f origin, sf::Vector2f direction,
                 float maxDistance, const CollisionQueryFilter &filter,
                 RaycastResult *outResults, int capacity);
  int OverlapCircle(sf::Vector2f center, float radius,
                    const CollisionQueryFilter &filter,
                    OverlapResult *outResults, int capacity);
  int OverlapBox(sf::Vector2f center, sf::Vector2f halfExtents,
                 sf::Angle rotation, const CollisionQueryFilter &filter,
                 OverlapResult *outResults, int capacity);

  void Step(sf::Time elapsed);
  void SyncPosesFromTransforms();
  void DispatchEvents();

#ifdef ZORYNTH_DEBUG
  void SetDebugDrawEnabled(bool isEnabled) { m_isDebugDrawEnabled = isEnabled; }
  bool IsDebugDrawEnabled() const { return m_isDebugDrawEnabled; }
  void SetDebugDrawOptions(const physics::DebugDrawOptions &options) {
    m_debugDrawOptions = options;
  }
  const physics::DebugDrawOptions &GetDebugDrawOptions() const {
    return m_debugDrawOptions;
  }
  void DrawDebug(sf::RenderTarget &target) const;
#endif

  std::size_t GetColliderCount() const {
    return m_movableCount + m_staticCount;
  }

  physics::PhysicsScene &GetScene() { return m_scene; }
  const physics::PhysicsScene &GetScene() const { return m_scene; }

private:
  static std::uint64_t EncodeUserData(ZObjectId id);
  static ZObjectId DecodeUserData(std::uint64_t userData);

  void SyncIn();
  void SyncOut();
  Handle<ColliderComponent> ResolveCollider(std::uint64_t userData) const;
  void Notify(const CollisionEvent &event) const;
  physics::QueryFilter ToLibraryFilter(const CollisionQueryFilter &filter) const;
  bool ToRaycastResult(const physics::RaycastHit &hit,
                       RaycastResult &outResult) const;
  int ToOverlapResults(int hitCount, OverlapResult *outResults) const;
  static int ClampCapacity(int capacity);

  physics::PhysicsScene m_scene;
  ZObjectRegistry *m_registry = nullptr;
#ifdef ZORYNTH_DEBUG
  bool m_isDebugDrawEnabled = false;
  physics::DebugDrawOptions m_debugDrawOptions{};
#endif
  physics::RaycastHit m_raycastBuffer[MaxQueryResults]{};
  physics::OverlapHit m_overlapBuffer[MaxQueryResults]{};
  // Les statiques ne sont synchronisés qu'à l'enregistrement ou sur
  // changement explicite (SetOffset, SetTransform du collider) : seuls les
  // mobiles sont parcourus à chaque frame.
  Handle<ColliderComponent> m_movableColliders[MaxMovableColliders]{};
  std::size_t m_movableCount = 0;
  Handle<ColliderComponent> m_staticColliders[MaxStaticColliders]{};
  std::size_t m_staticCount = 0;
};
} // namespace zorynth

#endif // __PHYSICS_MANAGER
