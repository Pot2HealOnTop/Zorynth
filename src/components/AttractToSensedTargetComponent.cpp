#include "components/AttractToSensedTargetComponent.h"
#include "components/ColliderComponent.h"
#include "components/TargetSensorComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(AttractToSensedTargetComponent);

zorynth::AttractToSensedTargetComponent::AttractToSensedTargetComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::AttractToSensedTargetComponent::Initialize(const GameContext &) {
  if (!m_transform.IsValid()) {
    Fatal("AttractToSensedTargetComponent::Initialize: no transform to move");
  }
  if (!m_sensor.IsValid()) {
    Fatal("AttractToSensedTargetComponent::Initialize: no sensor to read");
  }
}

void zorynth::AttractToSensedTargetComponent::Update(
    const GameContext &context) {
  if (!m_target.IsValid()) {
    AcquireNearestTarget();
  }
  if (m_target.IsValid()) {
    MoveTowardTarget(context.ElapsedTime.asSeconds());
  }
}

void zorynth::AttractToSensedTargetComponent::CleanUp(const GameContext &) {}

void zorynth::AttractToSensedTargetComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<TargetSensorComponent> sensor = m_sensor;
  visitor.Field("sensor", sensor);
  SetSensor(sensor);
  float acceleration = m_acceleration;
  visitor.Field("acceleration", acceleration);
  SetAcceleration(acceleration);
  float maxSpeed = m_maxSpeed;
  visitor.Field("max_speed", maxSpeed);
  SetMaxSpeed(maxSpeed);
}

void zorynth::AttractToSensedTargetComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("AttractToSensedTargetComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}

void zorynth::AttractToSensedTargetComponent::SetSensor(
    Handle<TargetSensorComponent> sensor) {
  if (sensor.IsValid() && sensor.Get().GetOwner() != GetOwner()) {
    Fatal("AttractToSensedTargetComponent::SetSensor: sensor owned by "
          "another entity");
  }
  m_sensor = sensor;
}

void zorynth::AttractToSensedTargetComponent::SetAcceleration(
    float acceleration) {
  if (acceleration < 0.f) {
    Fatal("AttractToSensedTargetComponent::SetAcceleration: negative "
          "acceleration");
  }
  m_acceleration = acceleration;
}

void zorynth::AttractToSensedTargetComponent::SetMaxSpeed(float maxSpeed) {
  if (maxSpeed < 0.f) {
    Fatal("AttractToSensedTargetComponent::SetMaxSpeed: negative max speed");
  }
  m_maxSpeed = maxSpeed;
}

void zorynth::AttractToSensedTargetComponent::AcquireNearestTarget() {
  const TargetSensorComponent &sensor = m_sensor.Get();
  const int nearest = sensor.FindNearest();
  if (nearest < 0) {
    return;
  }
  const Handle<ColliderComponent> collider = sensor.GetTarget(nearest).Collider;
  if (collider.IsValid()) {
    m_target = collider.Get().GetTransform();
  }
}

void zorynth::AttractToSensedTargetComponent::MoveTowardTarget(float seconds) {
  Transform &transform = m_transform.Get();
  const sf::Vector2f toTarget =
      m_target.Get().GetPosition() - transform.GetPosition();
  const float distance = toTarget.length();
  if (distance <= 0.f) {
    return;
  }
  m_speed += m_acceleration * seconds;
  if (m_speed > m_maxSpeed) {
    m_speed = m_maxSpeed;
  }
  float step = m_speed * seconds;
  if (step > distance) {
    step = distance;
  }
  transform.Translate(toTarget / distance * step);
}
