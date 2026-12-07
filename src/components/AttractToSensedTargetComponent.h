#ifndef __ATTRACT_TO_SENSED_TARGET_COMPONENT
#define __ATTRACT_TO_SENSED_TARGET_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class TargetSensorComponent;
class Transform;

class AttractToSensedTargetComponent : public Component {
public:
  explicit AttractToSensedTargetComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetSensor(Handle<TargetSensorComponent> sensor);
  Handle<TargetSensorComponent> GetSensor() { return m_sensor; }
  Handle<const TargetSensorComponent> GetSensor() const { return m_sensor; }

  void SetAcceleration(float acceleration);
  float GetAcceleration() const { return m_acceleration; }

  void SetMaxSpeed(float maxSpeed);
  float GetMaxSpeed() const { return m_maxSpeed; }

  Handle<const Transform> GetTarget() const { return m_target; }
  float GetSpeed() const { return m_speed; }

private:
  void AcquireNearestTarget();
  void MoveTowardTarget(float seconds);

  Handle<Transform> m_transform;
  Handle<TargetSensorComponent> m_sensor;
  float m_acceleration = 0.f;
  float m_maxSpeed = 0.f;
  Handle<const Transform> m_target;
  float m_speed = 0.f;
};
} // namespace zorynth

#endif // __ATTRACT_TO_SENSED_TARGET_COMPONENT
