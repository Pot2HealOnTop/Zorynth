#ifndef __MOVEMENT_COMPONENT
#define __MOVEMENT_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class Transform;
class ColliderComponent;

class MovementComponent : public Component {
public:
  static constexpr float DefaultAcceleration = 2000.f;
  static constexpr float DefaultMaxSpeed = 300.f;
  static constexpr float DefaultFriction = 1800.f;
  static constexpr float DefaultStopThreshold = 5.f;

  explicit MovementComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  // Avec un collider simulé, le déplacement passe par la physique ; sinon le
  // Transform est translaté directement.
  void SetCollider(Handle<ColliderComponent> collider);
  Handle<ColliderComponent> GetCollider() { return m_collider; }
  Handle<const ColliderComponent> GetCollider() const { return m_collider; }

  void AddMoveInput(sf::Vector2f input);
  void AddImpulse(sf::Vector2f impulse);
  bool IsStaggered() const { return m_isStaggered; }
  void SetRooted(bool isRooted) { m_isRooted = isRooted; }
  bool IsRooted() const { return m_isRooted; }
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
  void RecoverFromStagger(float deltaSeconds);
  void ApplyPendingImpulse();
  bool IsDrivenByCollider() const;

  Handle<Transform> m_transform;
  Handle<ColliderComponent> m_collider;
  sf::Vector2f m_moveInput{};
  sf::Vector2f m_velocity{};
  sf::Vector2f m_pendingImpulse{};
  float m_acceleration = DefaultAcceleration;
  float m_maxSpeed = DefaultMaxSpeed;
  float m_friction = DefaultFriction;
  float m_stopThreshold = DefaultStopThreshold;
  bool m_isStaggered = false;
  bool m_isRooted = false;
};
} // namespace zorynth

#endif // __MOVEMENT_COMPONENT
