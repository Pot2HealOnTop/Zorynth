#include "components/RangeStatComponent.h"
#include "components/SlashTrailComponent.h"
#include "components/StatsComponent.h"
#include "components/TargetSensorComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(RangeStatComponent);

zorynth::RangeStatComponent::RangeStatComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::RangeStatComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("RangeStatComponent::Initialize: no sensor to drive");
  }
  m_baseRange = m_sensor.Get().GetRadius();
  m_baseTrailOuterRadius =
      m_trail.IsValid() ? m_trail.Get().GetOuterRadius() : 0.f;
  m_watcher.Reset();
}

void zorynth::RangeStatComponent::Update(const GameContext &) {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats != nullptr && m_sensor.IsValid()) {
    ApplyRange(stats->Apply(Stat::Range, m_baseRange));
  }
}

void zorynth::RangeStatComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::RangeStatComponent::Describe(FieldVisitor &visitor) {
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<SlashTrailComponent> trail = m_trail;
  visitor.Field("trail", trail);
  SetTrail(trail);
}

void zorynth::RangeStatComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("RangeStatComponent::SetSensor: sensor owned by another entity");
  }
  m_sensor = sensor;
}

void zorynth::RangeStatComponent::SetTrail(Handle<SlashTrailComponent> trail) {
  if (trail.IsValid() && trail.Get().GetOwner() != GetOwner()) {
    Fatal("RangeStatComponent::SetTrail: trail owned by another entity");
  }
  m_trail = trail;
}

void zorynth::RangeStatComponent::ApplyRange(float range) {
  m_sensor.Get().SetRadius(range);
  if (!m_trail.IsValid() || m_baseRange <= 0.f) {
    return;
  }
  SlashTrailComponent &trail = m_trail.Get();
  const float outerRadius = m_baseTrailOuterRadius * range / m_baseRange;
  const float innerRadius = trail.GetInnerRadius();
  trail.SetRadii(innerRadius < outerRadius ? innerRadius : outerRadius,
                 outerRadius);
}
