#ifndef __WORLD
#define __WORLD

#include "core/CameraManager.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/Handle.h"
#include "core/PhysicsManager.h"
#include "core/RenderManager.h"
#include "core/ZObjectRegistry.h"
#include <cstddef>
#include <type_traits>
#include <utility>

namespace zorynth {
struct GameContext;
class World {
public:
  static constexpr std::size_t MaxEntities = 1024;
  static constexpr std::size_t MaxPendingSpawn = 256;
  static constexpr std::size_t MaxPendingDestroy = 256;

  World() = default;
  World(const World &) = delete;
  World(World &&) = delete;
  World &operator=(const World &) = delete;
  World &operator=(World &&) = delete;
  ~World() = default;

  void Initialize(GameContext &context);
  void Update(GameContext &context);
  void Render(sf::RenderTarget &target);
  void CleanUp(GameContext &context);

  template <typename T, typename... Args> Handle<T> Spawn(Args &&...args) {
    static_assert(std::is_base_of_v<Entity, T>,
                  "T must derive from zorynth::Entity");
    if (m_pendingSpawnCount >= MaxPendingSpawn) {
      Fatal("World::Spawn: pending spawn capacity exceeded");
    }
    OwningHandle<T> entity =
        OwningHandle<T>::Create(m_registry, *this, std::forward<Args>(args)...);
    const Handle<T> handle = entity.GetHandle();
    m_pendingSpawn[m_pendingSpawnCount] = std::move(entity);
    m_pendingSpawnCount++;
    return handle;
  }

  void Destroy(Handle<Entity> entity);
  bool IsPendingDestroy(Handle<const Entity> entity) const;

  ZObjectRegistry &GetRegistry() { return m_registry; }
  const ZObjectRegistry &GetRegistry() const { return m_registry; }

  RenderManager &GetRenderer() { return m_renderer; }
  const RenderManager &GetRenderer() const { return m_renderer; }

  PhysicsManager &GetPhysics() { return m_physics; }
  const PhysicsManager &GetPhysics() const { return m_physics; }

  CameraManager &GetCameras() { return m_cameras; }
  const CameraManager &GetCameras() const { return m_cameras; }

private:
  void FlushDestroy(GameContext &context);
  void FlushSpawn(GameContext &context);

  ZObjectRegistry m_registry{};
  RenderManager m_renderer{};
  PhysicsManager m_physics{};
  CameraManager m_cameras{};
  OwningHandle<Entity> m_entities[MaxEntities]{};
  std::size_t m_entityCount = 0;
  OwningHandle<Entity> m_pendingSpawn[MaxPendingSpawn]{};
  std::size_t m_pendingSpawnCount = 0;
  Handle<Entity> m_pendingDestroy[MaxPendingDestroy]{};
  std::size_t m_pendingDestroyCount = 0;
};
} // namespace zorynth

#endif // __WORLD
