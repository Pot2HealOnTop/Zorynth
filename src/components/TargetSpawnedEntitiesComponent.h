#ifndef __TARGET_SPAWNED_ENTITIES_COMPONENT
#define __TARGET_SPAWNED_ENTITIES_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IWaveListener.h"

namespace zorynth {
class TargetSensorComponent;
class Transform;
class WaveSpawnerComponent;

class TargetSpawnedEntitiesComponent : public Component, public IWaveListener {
public:
  explicit TargetSpawnedEntitiesComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;
  void OnEntitySpawned(Handle<WaveSpawnerComponent> spawner,
                       Handle<Entity> entity) override;

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<const WaveSpawnerComponent> GetSpawner() const { return m_spawner; }

  Handle<const Transform> GetTarget() const { return m_target; }

private:
  void RememberSensedTarget();

  Handle<TargetSensorComponent> m_sensor;
  Handle<WaveSpawnerComponent> m_spawner;
  Handle<const Transform> m_target;
};
} // namespace zorynth

#endif // __TARGET_SPAWNED_ENTITIES_COMPONENT
