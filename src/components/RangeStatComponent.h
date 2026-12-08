#ifndef __RANGE_STAT_COMPONENT
#define __RANGE_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class TargetSensorComponent;
class SlashTrailComponent;

class RangeStatComponent : public Component {
public:
  explicit RangeStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<TargetSensorComponent> GetSensor() { return m_sensor; }
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetTrail(Handle<SlashTrailComponent> trail);
  Handle<SlashTrailComponent> GetTrail() { return m_trail; }
  Handle<const SlashTrailComponent> GetTrail() const { return m_trail; }

private:
  void ApplyRange(float range);

  Handle<TargetSensorComponent> m_sensor;
  Handle<SlashTrailComponent> m_trail;
  float m_baseRange = 0.f;
  float m_baseTrailOuterRadius = 0.f;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __RANGE_STAT_COMPONENT
