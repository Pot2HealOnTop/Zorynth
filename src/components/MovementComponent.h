#ifndef __MOVEMENT_COMPONENT
#define __MOVEMENT_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class Transform;

class MovementComponent : public Component {
public:
  static constexpr float DefaultAcceleration = 2000.f;
  static constexpr float DefaultMaxSpeed = 300.f;
  static constexpr float DefaultFriction = 1500.f;
  static constexpr float DefaultStopThreshold = 5.f;

  MovementComponent(Handle<Entity> owner, Handle<Transform> transform);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void AddMoveInput(sf::Vector2f input);
  sf::Vector2f GetMoveInput() const { return m_moveInput; }
  sf::Vector2f GetVelocity() const { return m_velocity; }

  void SetAcceleration(float acceleration);
  float GetAcceleration() const { return m_acceleration; }

  void SetMaxSpeed(float maxSpeed);
  float GetMaxSpeed() const { return m_maxSpeed; }

  void SetFriction(float friction);
  float GetFriction() const { return m_friction; }

  void SetStopThreshold(float stopThreshold);
  float GetStopThreshold() const { return m_stopThreshold; }

private:
  static float EvaluateAccelerationScale(float alignment);

  void Accelerate(sf::Vector2f direction, float deltaSeconds);
  void ApplyFriction(float deltaSeconds);
  void ClampVelocity();

  Handle<Transform> m_transform;
  sf::Vector2f m_moveInput{};
  sf::Vector2f m_velocity{};
  float m_acceleration = DefaultAcceleration;
  float m_maxSpeed = DefaultMaxSpeed;
  float m_friction = DefaultFriction;
  float m_stopThreshold = DefaultStopThreshold;
};
} // namespace zorynth

#endif // __MOVEMENT_COMPONENT
