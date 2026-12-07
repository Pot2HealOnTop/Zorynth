#include "components/ExperiencePickupComponent.h"
#include "components/ColliderComponent.h"
#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

REGISTER_COMPONENT(ExperiencePickupComponent);

zorynth::ExperiencePickupComponent::ExperiencePickupComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ExperiencePickupComponent::SetCollider(
    Handle<ColliderComponent> collider) {
  if (collider.IsValid() && collider.Get().GetOwner() != GetOwner()) {
    Fatal("ExperiencePickupComponent::SetCollider: collider owned by another "
          "entity");
  }
  m_collider = collider;
}

void zorynth::ExperiencePickupComponent::SetAmount(int amount) {
  if (amount <= 0) {
    Fatal("ExperiencePickupComponent::SetAmount: amount must be positive");
  }
  m_amount = amount;
}

void zorynth::ExperiencePickupComponent::Initialize(
    const GameContext &context) {
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::ExperiencePickupComponent::Update(const GameContext &) {}

void zorynth::ExperiencePickupComponent::CleanUp(const GameContext &context) {
  context.Physics.Unsubscribe(m_collider, HandleOf(*this));
}

void zorynth::ExperiencePickupComponent::OnBeginOverlap(
    const CollisionEvent &event) {
  if (m_isCollected || !event.OtherEntity.IsValid()) {
    return;
  }
  Handle<ExperienceComponent> experience =
      event.OtherEntity.Get().GetComponent<ExperienceComponent>();
  if (!experience.IsValid()) {
    return;
  }
  experience.Get().AddExperience(m_amount);
  m_isCollected = true;
  GetOwner().Get().Destroy();
}

void zorynth::ExperiencePickupComponent::Describe(FieldVisitor &visitor) {
  Handle<ColliderComponent> collider = m_collider;
  visitor.Field("collider", collider);
  SetCollider(collider);
  int amount = m_amount;
  visitor.Field("amount", amount);
  SetAmount(amount);
}
