#include "components/TargetSpawnedEntitiesComponent.h"
#include "components/KeepDistanceFromTargetComponent.h"
#include "components/MoveTowardTargetComponent.h"
#include "components/ShootWhileStoppedComponent.h"
#include "components/SideAnimatorComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/Transform.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(TargetSpawnedEntitiesComponent);

zorynth::TargetSpawnedEntitiesComponent::TargetSpawnedEntitiesComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::TargetSpawnedEntitiesComponent::Initialize(const GameContext &) {
  if (!m_sensor.IsValid()) {
    Fatal("TargetSpawnedEntitiesComponent::Initialize: no sensor to read");
  }
  if (!m_spawner.IsValid()) {
    Fatal("TargetSpawnedEntitiesComponent::Initialize: no spawner to listen "
          "to");
  }
  m_spawner.Get().Subscribe(HandleOf(*this));
}

void zorynth::TargetSpawnedEntitiesComponent::Update(const GameContext &) {
  RememberSensedTarget();
}

void zorynth::TargetSpawnedEntitiesComponent::CleanUp(const GameContext &) {
  if (m_spawner.IsValid()) {
    m_spawner.Get().Unsubscribe(HandleOf(*this));
  }
  m_target.Reset();
}

void zorynth::TargetSpawnedEntitiesComponent::Describe(FieldVisitor &visitor) {
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
}

void zorynth::TargetSpawnedEntitiesComponent::OnEntitySpawned(
    Handle<WaveSpawnerComponent>, Handle<Entity> entity) {
  RememberSensedTarget();
  const Handle<MoveTowardTargetComponent> mover =
      entity.Get().GetComponent<MoveTowardTargetComponent>();
  if (mover.IsValid() && m_target.IsValid()) {
    mover.Get().SetTarget(m_target);
  }
  const Handle<KeepDistanceFromTargetComponent> keeper =
      entity.Get().GetComponent<KeepDistanceFromTargetComponent>();
  if (keeper.IsValid() && m_target.IsValid()) {
    keeper.Get().SetTarget(m_target);
  }
  const Handle<ShootWhileStoppedComponent> shooter =
      entity.Get().GetComponent<ShootWhileStoppedComponent>();
  if (shooter.IsValid() && m_target.IsValid()) {
    shooter.Get().SetTarget(m_target);
  }
  const Handle<SideAnimatorComponent> animator =
      entity.Get().GetComponent<SideAnimatorComponent>();
  if (animator.IsValid() && m_target.IsValid()) {
    animator.Get().SetTarget(m_target);
  }
}

void zorynth::TargetSpawnedEntitiesComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("TargetSpawnedEntitiesComponent::SetSensor: sensor owned by "
          "another entity");
  }
  m_sensor = sensor;
}

void zorynth::TargetSpawnedEntitiesComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("TargetSpawnedEntitiesComponent::SetSpawner: spawner owned by "
          "another entity");
  }
  m_spawner = spawner;
}

void zorynth::TargetSpawnedEntitiesComponent::RememberSensedTarget() {
  if (!m_sensor.IsValid() || m_sensor.Get().GetTargetCount() == 0) {
    return;
  }
  const Handle<Entity> entity = m_sensor.Get().GetTarget(0).OwnerEntity;
  if (entity.IsValid()) {
    m_target = entity.Get().GetComponent<Transform>();
  }
}
