#include "components/BoxColliderComponent.h"
#include "core/Fatal.h"

zorynth::BoxColliderComponent::BoxColliderComponent(Handle<Entity> owner,
                                                    Handle<Transform> transform,
                                                    sf::Vector2f halfExtents)
    : ColliderComponent(owner, transform) {
  SetHalfExtents(halfExtents);
}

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
