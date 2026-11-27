#ifndef __WORLD
#define __WORLD

#include "Entity.h"
#include <functional>
#include <memory>
#include <type_traits>
#include <utility>
#include <vector>

namespace zorynth {
struct GameContext;
class World {
public:
  World() = default;
  World(const World &) = delete;
  World(World &&) = delete;
  World &operator=(const World &) = delete;
  World &operator=(World &&) = delete;
  ~World() = default;

  void Initialize(GameContext &context);
  void Update(GameContext &context);
  void CleanUp(GameContext &context);

  template <typename T, typename... Args> T &Spawn(Args &&...args) {
    static_assert(std::is_base_of_v<Entity, T>,
                  "T must derive from zorynth::Entity");
    auto entity = std::make_unique<T>(*this, std::forward<Args>(args)...);
    T &ref = *entity;
    m_pendingSpawn.push_back(std::move(entity));
    return ref;
  }

  void Destroy(Entity &entity);
  bool IsPendingDestroy(const Entity &entity) const;

private:
  void FlushDestroy(GameContext &context);
  void FlushSpawn(GameContext &context);

  std::vector<std::unique_ptr<Entity>> m_entities{};
  std::vector<std::unique_ptr<Entity>> m_pendingSpawn{};
  std::vector<std::reference_wrapper<Entity>> m_pendingDestroy{};
};
} // namespace zorynth

#endif // __WORLD
