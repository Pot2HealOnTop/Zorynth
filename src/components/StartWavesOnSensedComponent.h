#ifndef __START_WAVES_ON_SENSED_COMPONENT
#define __START_WAVES_ON_SENSED_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class TargetSensorComponent;
class WaveSpawnerComponent;

class StartWavesOnSensedComponent : public Component {
public:
  explicit StartWavesOnSensedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<const WaveSpawnerComponent> GetSpawner() const { return m_spawner; }

private:
  Handle<TargetSensorComponent> m_sensor;
  Handle<WaveSpawnerComponent> m_spawner;
};
} // namespace zorynth

#endif // __START_WAVES_ON_SENSED_COMPONENT
