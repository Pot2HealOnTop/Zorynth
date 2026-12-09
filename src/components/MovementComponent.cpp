#include "components/MovementComponent.h"
#include "components/ColliderComponent.h"
#include "components/Transform.h"
#include "core/Component.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

namespace {
constexpr sf::Vector2f Zero{0.f, 0.f};
constexpr float FullAlignment = 1.f;
constexpr float DefaultAccelerationScale = 1.f;
constexpr float ReverseAccelerationScale = 2.f;

REGISTER_COMPONENT(MovementComponent);
} // namespace

zorynth::MovementComponent::MovementComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::MovementComponent::Initialize(const GameContext &) {}

void zorynth::MovementComponent::Update(const GameContext &context) {
  const float deltaSeconds = context.ElapsedTime.asSeconds();
  const sf::Vector2f input = m_isRooted ? Zero : m_moveInput;
  m_moveInput = Zero;
  const bool isDrivenByCollider = IsDrivenByCollider();

  // La vitesse effective (projetée contre les obstacles) remplace la vitesse
  // courante : sans ça on continuerait d'accélérer dans un mur.
  if (isDrivenByCollider) {
    m_collider.Get().ConsumeVelocityFeedback(m_velocity);
  }
  ApplyPendingImpulse();

  if (m_isStaggered) {
    RecoverFromStagger(deltaSeconds);
  } else if (input == Zero) {
    ApplyFriction(deltaSeconds);
  } else {
    Accelerate(input.normalized(), deltaSeconds);
  }
  if (!m_isStaggered) {
    ClampVelocity();
  }

  if (m_collider.IsValid()) {
    m_collider.Get().SetDesiredVelocity(m_velocity);
  }
  if (!isDrivenByCollider && m_transform.IsValid()) {
    m_transform.Get().Translate(m_velocity * deltaSeconds);
  }
}

void zorynth::MovementComponent::CleanUp(const GameContext &) {
  m_moveInput = Zero;
  m_velocity = Zero;
  m_pendingImpulse = Zero;
  m_isStaggered = false;
}

void zorynth::MovementComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("MovementComponent::SetTransform: transform owned by another entity");
  }
  m_transform = transform;
}

void zorynth::MovementComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("MovementComponent::SetCollider: collider owned by another entity");
  }
  m_collider = collider;
}

bool zorynth::MovementComponent::IsDrivenByCollider() const {
  return m_collider.IsValid() && m_collider.Get().IsSimulated();
}

void zorynth::MovementComponent::AddMoveInput(sf::Vector2f input) {
  m_moveInput += input;
}

void zorynth::MovementComponent::AddImpulse(sf::Vector2f impulse) {
  m_pendingImpulse += impulse;
}

void zorynth::MovementComponent::ApplyPendingImpulse() {
  if (m_pendingImpulse == Zero) {
    return;
  }
  m_velocity += m_pendingImpulse;
  m_pendingImpulse = Zero;
  m_isStaggered = m_velocity.lengthSquared() > m_maxSpeed * m_maxSpeed;
}

void zorynth::MovementComponent::SetAcceleration(float acceleration) {
  if (acceleration < 0.f) {
    Fatal("MovementComponent::SetAcceleration: negative acceleration");
  }
  m_acceleration = acceleration;
}

void zorynth::MovementComponent::SetMaxSpeed(float maxSpeed) {
  if (maxSpeed < 0.f) {
    Fatal("MovementComponent::SetMaxSpeed: negative max speed");
  }
  m_maxSpeed = maxSpeed;
}

void zorynth::MovementComponent::SetFriction(float friction) {
  if (friction < 0.f) {
    Fatal("MovementComponent::SetFriction: negative friction");
  }
  m_friction = friction;
}

void zorynth::MovementComponent::SetStopThreshold(float stopThreshold) {
  if (stopThreshold < 0.f) {
    Fatal("MovementComponent::SetStopThreshold: negative stop threshold");
  }
  m_stopThreshold = stopThreshold;
}

float zorynth::MovementComponent::EvaluateAccelerationScale(float alignment) {
  return alignment < 0.f ? ReverseAccelerationScale : DefaultAccelerationScale;
}

void zorynth::MovementComponent::Accelerate(sf::Vector2f direction,
                                            float deltaSeconds) {
  const float alignment = m_velocity == Zero
                              ? FullAlignment
                              : direction.dot(m_velocity.normalized());
  m_velocity +=
      direction *
      (m_acceleration * EvaluateAccelerationScale(alignment) * deltaSeconds);
}

void zorynth::MovementComponent::ApplyFriction(float deltaSeconds) {
  const float speed = m_velocity.length();
  const float slowedSpeed = speed - m_friction * deltaSeconds;
  if (slowedSpeed <= m_stopThreshold) {
    m_velocity = Zero;
    return;
  }
  m_velocity *= slowedSpeed / speed;
}

void zorynth::MovementComponent::RecoverFromStagger(float deltaSeconds) {
  ApplyFriction(deltaSeconds);
  m_isStaggered = m_velocity.lengthSquared() > m_maxSpeed * m_maxSpeed;
}

void zorynth::MovementComponent::ClampVelocity() {
  if (m_velocity.lengthSquared() > m_maxSpeed * m_maxSpeed) {
    m_velocity = m_velocity.normalized() * m_maxSpeed;
  }
}

void zorynth::MovementComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  float acceleration = m_acceleration;
  visitor.Field("acceleration", acceleration);
  SetAcceleration(acceleration);
  float maxSpeed = m_maxSpeed;
  visitor.Field("max_speed", maxSpeed);
  SetMaxSpeed(maxSpeed);
  float friction = m_friction;
  visitor.Field("friction", friction);
  SetFriction(friction);
  float stopThreshold = m_stopThreshold;
  visitor.Field("stop_threshold", stopThreshold);
  SetStopThreshold(stopThreshold);
}
