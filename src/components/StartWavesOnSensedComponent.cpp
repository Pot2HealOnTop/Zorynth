#include "components/StartWavesOnSensedComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(StartWavesOnSensedComponent);

zorynth::StartWavesOnSensedComponent::StartWavesOnSensedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::StartWavesOnSensedComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("StartWavesOnSensedComponent::Initialize: no sensor to watch");
  }
  if (!m_spawner.IsValid()) {
    Fatal("StartWavesOnSensedComponent::Initialize: no spawner to start");
  }
}

void zorynth::StartWavesOnSensedComponent::Update(const GameContext &) {
  if (m_sensor.IsValid() && m_spawner.IsValid() &&
      m_sensor.Get().GetTargetCount() > 0) {
    m_spawner.Get().Start();
  }
}

void zorynth::StartWavesOnSensedComponent::CleanUp(const GameContext &) {}

void zorynth::StartWavesOnSensedComponent::Describe(FieldVisitor &visitor) {
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
}

void zorynth::StartWavesOnSensedComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("StartWavesOnSensedComponent::SetSensor: sensor owned by another "
          "entity");
  }
  m_sensor = sensor;
}

void zorynth::StartWavesOnSensedComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("StartWavesOnSensedComponent::SetSpawner: spawner owned by another "
          "entity");
  }
  m_spawner = spawner;
}
