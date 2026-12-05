#include "components/BoxColliderComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

namespace {
const zorynth::ComponentRegistration<zorynth::BoxColliderComponent>
    Registration("BoxColliderComponent");
} // namespace

zorynth::BoxColliderComponent::BoxColliderComponent(Handle<Entity> owner)
    : ColliderComponent(owner) {}

void zorynth::BoxColliderComponent::SetHalfExtents(sf::Vector2f halfExtents) {
  if (halfExtents.x < 0.f || halfExtents.y < 0.f) {
    Fatal("BoxColliderComponent::SetHalfExtents: negative half extents");
  }
  m_halfExtents = halfExtents;
  RefreshShape();
}

zorynth::physics::Shape zorynth::BoxColliderComponent::BuildLocalShape() const {
  return physics::MakeShape(
      physics::Obb{{0.f, 0.f}, m_halfExtents, sf::Angle::Zero});
}

void zorynth::BoxColliderComponent::Initialize_impl(const GameContext &) {}

void zorynth::BoxColliderComponent::CleanUp_impl(const GameContext &) {}

void zorynth::BoxColliderComponent::Describe(FieldVisitor &visitor) {
  ColliderComponent::Describe(visitor);
  sf::Vector2f halfExtents = m_halfExtents;
  visitor.Field("half_extents", halfExtents);
  SetHalfExtents(halfExtents);
}
