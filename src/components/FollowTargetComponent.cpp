#include "components/FollowTargetComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include <SFML/System/Angle.hpp>
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

namespace {
const sf::Time MaxStep = sf::seconds(0.05f);

REGISTER_COMPONENT(FollowTargetComponent);
} // namespace

zorynth::FollowTargetComponent::FollowTargetComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::FollowTargetComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("FollowTargetComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::FollowTargetComponent::Initialize(const GameContext &) {
  Snap();
}

void zorynth::FollowTargetComponent::Update(const GameContext &context) {
  if (!m_transform.IsValid() || !m_target.IsValid()) {
    return;
  }
  const sf::Time step =
      context.ElapsedTime < MaxStep ? context.ElapsedTime : MaxStep;
  const float dt = step.asSeconds();
  const float omega = sf::degrees(360.f).asRadians() * m_frequency;
  const sf::Vector2f target = m_target.Get().GetPosition();
  sf::Vector2f position = m_transform.Get().GetPosition();

  const sf::Vector2f acceleration = (target - position) * omega * omega -
                                    m_velocity * 2.f * m_damping * omega;
  m_velocity += acceleration * dt;
  position += m_velocity * dt;

  const sf::Vector2f offset = position - target;
  if (offset.lengthSquared() > m_maxDistance * m_maxDistance) {
    position = target + offset.normalized() * m_maxDistance;
  }
  m_transform.Get().SetPosition(position);
}

void zorynth::FollowTargetComponent::CleanUp(const GameContext &) {}

void zorynth::FollowTargetComponent::SetTarget(Handle<const Transform> target) {
  m_target = target;
}

void zorynth::FollowTargetComponent::SetFrequency(float frequency) {
  if (frequency <= 0.f) {
    Fatal("FollowTargetComponent::SetFrequency: frequency must be positive");
  }
  m_frequency = frequency;
}

void zorynth::FollowTargetComponent::SetDamping(float damping) {
  if (damping < 0.f) {
    Fatal("FollowTargetComponent::SetDamping: negative damping");
  }
  m_damping = damping;
}

void zorynth::FollowTargetComponent::SetMaxDistance(float maxDistance) {
  if (maxDistance < 0.f) {
    Fatal("FollowTargetComponent::SetMaxDistance: negative max distance");
  }
  m_maxDistance = maxDistance;
}

void zorynth::FollowTargetComponent::Snap() {
  m_velocity = {};
  if (m_transform.IsValid() && m_target.IsValid()) {
    m_transform.Get().SetPosition(m_target.Get().GetPosition());
  }
}

#ifdef ZORYNTH_DEBUG
void zorynth::FollowTargetComponent::DrawDebug(sf::RenderTarget &target) const {
  if (!m_target.IsValid()) {
    return;
  }
  debug::DrawCircleOutline(target, m_target.Get().GetPosition(), m_maxDistance,
                           sf::Color::Magenta);
}
#endif

void zorynth::FollowTargetComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  float frequency = m_frequency;
  visitor.Field("frequency", frequency);
  SetFrequency(frequency);
  float damping = m_damping;
  visitor.Field("damping", damping);
  SetDamping(damping);
  float maxDistance = m_maxDistance;
  visitor.Field("max_distance", maxDistance);
  SetMaxDistance(maxDistance);
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
}
