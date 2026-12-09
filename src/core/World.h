#ifndef __WORLD
#define __WORLD

#include "core/CameraManager.h"
#include "core/CommandQueue.h"
#include "core/Entity.h"
#include "core/Handle.h"
#include "core/ParticleManager.h"
#include "core/PhysicsManager.h"
#include "core/RandomGenerator.h"
#include "core/RenderManager.h"
#include "core/ZObjectRegistry.h"
#include <SFML/Graphics/View.hpp>
#include <cstddef>

namespace zorynth {
template <typename T> class AssetHandle;
class AssetManager;
class EntityAsset;
struct GameContext;
class World {
public:
  static constexpr std::size_t MaxEntities = 1024;
  static constexpr std::size_t MaxPendingSpawn = 256;
  static constexpr std::size_t MaxPendingDestroy = 256;

  explicit World(AssetManager &assets) : m_assets(assets) {}
  World(const World &) = delete;
  World(World &&) = delete;
  World &operator=(const World &) = delete;
  World &operator=(World &&) = delete;
  ~World() = default;

  void Initialize(GameContext &context);
  void Update(GameContext &context);
  void Render(sf::RenderTarget &target);
  void Render(sf::RenderTarget &target, const sf::View &view);
  void CleanUp(GameContext &context);

  Handle<Entity> Spawn();
  Handle<Entity> Spawn(const AssetHandle<EntityAsset> &asset);

  void Destroy(Handle<Entity> entity);
  bool IsPendingDestroy(Handle<const Entity> entity) const;

  void SetPaused(bool isPaused) { m_isPaused = isPaused; }
  bool IsPaused() const { return m_isPaused; }

  std::size_t GetEntityCount() const { return m_entityCount; }
  Handle<Entity> GetEntity(std::size_t index);

  AssetManager &GetAssets() { return m_assets; }

  ZObjectRegistry &GetRegistry() { return m_registry; }
  const ZObjectRegistry &GetRegistry() const { return m_registry; }

  RenderManager &GetRenderer() { return m_renderer; }
  const RenderManager &GetRenderer() const { return m_renderer; }

  PhysicsManager &GetPhysics() { return m_physics; }
  const PhysicsManager &GetPhysics() const { return m_physics; }

  CameraManager &GetCameras() { return m_cameras; }
  const CameraManager &GetCameras() const { return m_cameras; }

  CommandQueue &GetCommands() { return m_commands; }

  RandomGenerator &GetRandom() { return m_random; }

  ParticleManager &GetParticles() { return m_particles; }

private:
  void FlushDestroy(GameContext &context);
  void FlushSpawn(GameContext &context);
  bool ReturnToPool(Handle<Entity> entity, GameContext &context);

  AssetManager &m_assets;
  ZObjectRegistry m_registry{};
  RenderManager m_renderer{};
  PhysicsManager m_physics{};
  CameraManager m_cameras{};
  CommandQueue m_commands{};
  RandomGenerator m_random{};
  ParticleManager m_particles{*this};
  OwningHandle<Entity> m_entities[MaxEntities]{};
  std::size_t m_entityCount = 0;
  OwningHandle<Entity> m_pendingSpawn[MaxPendingSpawn]{};
  std::size_t m_pendingSpawnCount = 0;
  Handle<Entity> m_pendingDestroy[MaxPendingDestroy]{};
  std::size_t m_pendingDestroyCount = 0;
  bool m_isPaused = false;
};
} // namespace zorynth

#endif // __WORLD
