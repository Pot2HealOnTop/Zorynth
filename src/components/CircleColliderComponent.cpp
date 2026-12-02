#include "components/CircleColliderComponent.h"
#include "core/Fatal.h"

zorynth::CircleColliderComponent::CircleColliderComponent(
    Handle<Entity> owner, Handle<Transform> transform, float radius)
    : ColliderComponent(owner, transform) {
  SetRadius(radius);
}

void zorynth::CircleColliderComponent::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("CircleColliderComponent::SetRadius: negative radius");
  }
  m_radius = radius;
  RefreshShape();
}

zorynth::physics::Shape
zorynth::CircleColliderComponent::BuildLocalShape() const {
  return physics::MakeShape(physics::Circle{{0.f, 0.f}, m_radius});
}

void zorynth::CircleColliderComponent::Initialize_impl(const GameContext &) {}

void zorynth::CircleColliderComponent::CleanUp_impl(const GameContext &) {}
