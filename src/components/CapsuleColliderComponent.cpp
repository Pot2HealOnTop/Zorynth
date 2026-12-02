#include "components/CapsuleColliderComponent.h"
#include "core/Fatal.h"

zorynth::CapsuleColliderComponent::CapsuleColliderComponent(
    Handle<Entity> owner, Handle<Transform> transform, float halfLength,
    float radius)
    : ColliderComponent(owner, transform) {
  SetHalfLength(halfLength);
  SetRadius(radius);
}

void zorynth::CapsuleColliderComponent::SetHalfLength(float halfLength) {
  if (halfLength < 0.f) {
    Fatal("CapsuleColliderComponent::SetHalfLength: negative half length");
  }
  m_halfLength = halfLength;
  RefreshShape();
}

void zorynth::CapsuleColliderComponent::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("CapsuleColliderComponent::SetRadius: negative radius");
  }
  m_radius = radius;
  RefreshShape();
}

zorynth::physics::Shape
zorynth::CapsuleColliderComponent::BuildLocalShape() const {
  return physics::MakeShape(physics::Capsule{
      {0.f, -m_halfLength}, {0.f, m_halfLength}, m_radius});
}

void zorynth::CapsuleColliderComponent::Initialize_impl(const GameContext &) {}

void zorynth::CapsuleColliderComponent::CleanUp_impl(const GameContext &) {}
