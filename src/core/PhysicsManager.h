#ifndef __PHYSICS_MANAGER
#define __PHYSICS_MANAGER

#include "core/Handle.h"
#include "core/ZObject.h"
#include "physics/PhysicsScene.h"
#include <SFML/System/Time.hpp>
#include <cstddef>
#include <cstdint>

namespace zorynth {
class ColliderComponent;

class PhysicsManager {
public:
  static constexpr std::size_t MaxMovableColliders =
      physics::PhysicsScene::MaxMovableBodies;
  static constexpr std::size_t MaxStaticColliders =
      physics::PhysicsScene::MaxStaticBodies;

  PhysicsManager();
  PhysicsManager(const PhysicsManager &) = delete;
  PhysicsManager(PhysicsManager &&) = delete;
  PhysicsManager &operator=(const PhysicsManager &) = delete;
  PhysicsManager &operator=(PhysicsManager &&) = delete;
  ~PhysicsManager() = default;

  void Register(Handle<ColliderComponent> collider);
  void Unregister(Handle<ColliderComponent> collider);

  void Step(sf::Time elapsed);
  void DispatchEvents();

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

  physics::PhysicsScene m_scene;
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
