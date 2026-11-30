#ifndef __WORLD
#define __WORLD

#include "core/Entity.h"
#include <cassert>
#include <cstddef>
#include <memory>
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
  void Render(sf::RenderTarget &target) const;
  void CleanUp(GameContext &context);

  template <typename T, typename... Args> T &Spawn(Args &&...args) {
    static_assert(std::is_base_of_v<Entity, T>,
                  "T must derive from zorynth::Entity");
    assert(m_pendingSpawnCount < MaxPendingSpawn &&
           "World::Spawn: pending spawn capacity exceeded");
    std::unique_ptr<T> entity =
        std::make_unique<T>(*this, std::forward<Args>(args)...);
    T &ref = *entity;
    m_pendingSpawn[m_pendingSpawnCount] = std::move(entity);
    m_pendingSpawnCount++;
    return ref;
  }

  void Destroy(Entity &entity);
  bool IsPendingDestroy(const Entity &entity) const;

private:
  void FlushDestroy(GameContext &context);
  void FlushSpawn(GameContext &context);

  std::unique_ptr<Entity> m_entities[MaxEntities]{};
  std::size_t m_entityCount = 0;
  std::unique_ptr<Entity> m_pendingSpawn[MaxPendingSpawn]{};
  std::size_t m_pendingSpawnCount = 0;
  Entity *m_pendingDestroy[MaxPendingDestroy]{};
  std::size_t m_pendingDestroyCount = 0;
};
} // namespace zorynth

#endif // __WORLD
