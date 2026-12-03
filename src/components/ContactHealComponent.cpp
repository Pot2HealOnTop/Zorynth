#include "components/ContactHealComponent.h"
#include "components/ColliderComponent.h"
#include "core/Entity.h"
#include "core/GameContext.h"
#include "core/PhysicsManager.h"

zorynth::ContactHealComponent::ContactHealComponent(
    Handle<Entity> owner, Handle<ColliderComponent> collider,
    physics::CollisionChannel targetChannel, std::unique_ptr<Heal> heal)
    : Component(owner), m_collider(collider), m_targetChannel(targetChannel),
      m_heal(std::move(heal)) {}

void zorynth::ContactHealComponent::Initialize(const GameContext &context) {
  context.Physics.Subscribe(m_collider, HandleOf(*this));
}

void zorynth::ContactHealComponent::Update(const GameContext &) {}

void zorynth::ContactHealComponent::CleanUp(const GameContext &context) {
  context.Physics.Unsubscribe(m_collider, HandleOf(*this));
}

void zorynth::ContactHealComponent::OnHit(const CollisionEvent &event) {
  if (!m_heal || !event.Other.IsValid() || !event.OtherEntity.IsValid()) {
    return;
  }
  if (event.Other.Get().GetProfile().Channel != m_targetChannel) {
    return;
  }
  m_heal->Apply(event.OtherEntity.Get().GetComponent<HealthComponent>());
}
