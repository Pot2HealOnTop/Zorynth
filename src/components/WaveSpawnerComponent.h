#ifndef __WAVE_SPAWNER_COMPONENT
#define __WAVE_SPAWNER_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityWave.h"
#include "core/Component.h"
#include "core/EntityPool.h"
#include "core/Handle.h"
#include "core/IEntityPool.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class RandomGenerator;
class Transform;
class World;

struct WaveEntry {
  AssetHandle<EntityWaveAsset> Wave;

  void Describe(FieldVisitor &visitor);
};

class WaveSpawnerComponent : public Component, public IEntityPool {
public:
  static constexpr int MaxWaves = 12;
  static constexpr int MaxListeners = 8;
  static constexpr int NoWave = -1;

  enum class State { Idle, Spawning, Fighting, WaitingNextWave, Finished };

  explicit WaveSpawnerComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;
  void OnEntityReturned(Handle<Entity> entity) override;

  void SetTransform(Handle<Transform> transform);
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetAutoAdvance(bool isAutoAdvance) { m_isAutoAdvance = isAutoAdvance; }
  bool IsAutoAdvance() const { return m_isAutoAdvance; }
  void SetAutoStart(bool isAutoStart) { m_isAutoStart = isAutoStart; }
  bool IsAutoStart() const { return m_isAutoStart; }
  void SetSpawnRange(float minRange, float maxRange);
  float GetMinRange() const { return m_minRange; }
  float GetMaxRange() const { return m_maxRange; }

  bool Start();
  bool StartNextWave();
  void SkipToLastWave();
  State GetState() const { return m_state; }
  bool IsFinished() const { return m_state == State::Finished; }
  int GetWaveIndex() const { return m_waveIndex; }
  int GetWaveCount() const { return m_waveCount; }
  int GetAliveCount() const { return m_pool.GetActiveCount(); }

  void Subscribe(Handle<ZObject> listener);
  void Unsubscribe(Handle<ZObject> listener);

private:
  const EntityWave &GetCurrentWave() const;
  void StartWave(int waveIndex);
  void SpawnDueEntities();
  void SpawnEntity(const EntityWave &wave);
  sf::Vector2f ComputeSpawnOffset(const EntityWave &wave) const;
  void FinishWaveIfCleared();
  int CopyListeners(Handle<ZObject> (&listeners)[MaxListeners]) const;
  void NotifyWaveStarted();
  void NotifyEntitySpawned(Handle<Entity> entity);
  void NotifyWaveCleared();
  void NotifyAllWavesCleared();

  Handle<Transform> m_transform;
  WaveEntry m_waves[MaxWaves]{};
  int m_waveCount = 0;
  bool m_isAutoAdvance = true;
  bool m_isAutoStart = false;
  float m_minRange = 620.f;
  float m_maxRange = 800.f;
  State m_state = State::Idle;
  int m_waveIndex = NoWave;
  int m_spawnedCount = 0;
  sf::Time m_waveElapsed = sf::Time::Zero;
  World *m_world = nullptr;
  RandomGenerator *m_random = nullptr;
  EntityPool m_pool;
  Handle<ZObject> m_listeners[MaxListeners]{};
  int m_listenerCount = 0;
};
} // namespace zorynth

#endif // __WAVE_SPAWNER_COMPONENT
