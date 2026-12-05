#include "components/CircleColliderComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

namespace {
const zorynth::ComponentRegistration<zorynth::CircleColliderComponent>
    Registration("CircleColliderComponent");
} // namespace

zorynth::CircleColliderComponent::CircleColliderComponent(Handle<Entity> owner)
    : ColliderComponent(owner) {}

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

void zorynth::CircleColliderComponent::Describe(FieldVisitor &visitor) {
  ColliderComponent::Describe(visitor);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
}
