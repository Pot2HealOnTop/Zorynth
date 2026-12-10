#include "components/UpgradeDropPickupComponent.h"
#include "components/ColliderComponent.h"
#include "components/SkillChoiceComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

REGISTER_COMPONENT(UpgradeDropPickupComponent);

zorynth::UpgradeDropPickupComponent::UpgradeDropPickupComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::UpgradeDropPickupComponent::Initialize(
    const GameContext &context) {
  if (!m_collider.IsValid()) {
    Fatal("UpgradeDropPickupComponent::Initialize: no collider");
  }
  m_isCollected = false;
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::UpgradeDropPickupComponent::Update(const GameContext &) {}

void zorynth::UpgradeDropPickupComponent::CleanUp(const GameContext &context) {
  if (m_collider.IsValid()) {
    context.Physics.Unsubscribe(m_collider, HandleOf(*this));
  }
  m_isCollected = false;
}

void zorynth::UpgradeDropPickupComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
}

void zorynth::UpgradeDropPickupComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("UpgradeDropPickupComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::UpgradeDropPickupComponent::OnBeginOverlap(
    const CollisionEvent &event) {
  if (m_isCollected || !event.OtherEntity.IsValid()) {
    return;
  }
  const Handle<SkillChoiceComponent> choice =
      event.OtherEntity.Get().GetComponent<SkillChoiceComponent>();
  if (!choice.IsValid()) {
    return;
  }
  choice.Get().RequestOffer();
  m_isCollected = true;
  GetOwner().Get().Destroy();
}
