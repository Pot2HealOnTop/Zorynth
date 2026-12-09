#ifndef __PARTICLE_MANAGER
#define __PARTICLE_MANAGER

#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class ParticleBatchComponent;
class World;

class ParticleManager {
public:
  static constexpr int MaxEffects = 32;

  explicit ParticleManager(World &world) : m_world(world) {}
  ParticleManager(const ParticleManager &) = delete;
  ParticleManager(ParticleManager &&) = delete;
  ParticleManager &operator=(const ParticleManager &) = delete;
  ParticleManager &operator=(ParticleManager &&) = delete;
  ~ParticleManager() = default;

  void Emit(const AssetHandle<ParticleEffectAsset> &effect,
            sf::Vector2f position, sf::Vector2f direction);

private:
  ParticleBatchComponent &
  FindOrCreateBatch(const AssetHandle<ParticleEffectAsset> &effect);

  World &m_world;
  Handle<ParticleBatchComponent> m_batches[MaxEffects]{};
};
} // namespace zorynth

#endif // __PARTICLE_MANAGER
