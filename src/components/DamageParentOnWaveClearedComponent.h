#ifndef __DAMAGE_PARENT_ON_WAVE_CLEARED_COMPONENT
#define __DAMAGE_PARENT_ON_WAVE_CLEARED_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IWaveListener.h"

namespace zorynth {
class HealthComponent;
class Transform;

class DamageParentOnWaveClearedComponent : public Component,
                                           public IWaveListener {
public:
  explicit DamageParentOnWaveClearedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnWaveCleared(Handle<WaveSpawnerComponent> spawner,
                     int waveIndex) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<WaveSpawnerComponent> GetSpawner() { return m_spawner; }
  void SetMaxHealthFraction(float maxHealthFraction);
  float GetMaxHealthFraction() const { return m_maxHealthFraction; }

private:
  Handle<HealthComponent> FindParentHealth();

  Handle<Transform> m_transform;
  Handle<WaveSpawnerComponent> m_spawner;
  float m_maxHealthFraction = 0.f;
};
} // namespace zorynth

#endif // __DAMAGE_PARENT_ON_WAVE_CLEARED_COMPONENT
