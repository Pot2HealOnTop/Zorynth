#include "components/OrbitComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#ifdef ZORYNTH_DEBUG
#include "debug/DebugShapes.h"
#endif

REGISTER_COMPONENT(OrbitComponent);

zorynth::OrbitComponent::OrbitComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::OrbitComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("OrbitComponent::SetTransform: transform owned by another entity");
  }
  m_transform = transform;
}

void zorynth::OrbitComponent::Initialize(const GameContext &) { ApplyPose(); }

void zorynth::OrbitComponent::Update(const GameContext &context) {
  if (m_isPaused) {
    return;
  }
  SetAngle(m_angle + m_angularSpeed * context.ElapsedTime.asSeconds());
}

void zorynth::OrbitComponent::CleanUp(const GameContext &) {}

void zorynth::OrbitComponent::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("OrbitComponent::SetRadius: negative radius");
  }
  m_radius = radius;
  ApplyPose();
}

void zorynth::OrbitComponent::SetFacingOffset(sf::Angle offset) {
  m_facingOffset = offset;
  ApplyPose();
}

void zorynth::OrbitComponent::SetAngle(sf::Angle angle) {
  m_angle = angle.wrapSigned();
  ApplyPose();
}

void zorynth::OrbitComponent::ApplyPose() {
  if (m_transform.IsValid()) {
    m_transform.Get().SetLocal(sf::Vector2f(m_radius, m_angle),
                               m_angle + m_facingOffset);
  }
}

#ifdef ZORYNTH_DEBUG
void zorynth::OrbitComponent::DrawDebug(sf::RenderTarget &target) const {
  if (!m_transform.IsValid()) {
    return;
  }
  const Handle<const Transform> parent = m_transform.Get().GetParent();
  const sf::Vector2f center =
      parent.IsValid() ? parent.Get().GetPosition() : sf::Vector2f{};
  debug::DrawCircleOutline(target, center, m_radius, sf::Color::Cyan);
}
#endif

void zorynth::OrbitComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
  visitor.Field("angular_speed", m_angularSpeed);
  sf::Angle facingOffset = m_facingOffset;
  visitor.Field("facing_offset", facingOffset);
  SetFacingOffset(facingOffset);
  sf::Angle angle = m_angle;
  visitor.Field("angle", angle);
  SetAngle(angle);
  visitor.Field("paused", m_isPaused);
}
