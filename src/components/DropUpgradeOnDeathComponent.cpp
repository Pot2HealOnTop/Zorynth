#include "components/DropUpgradeOnDeathComponent.h"
#include "components/HealthComponent.h"
#include "components/Transform.h"
#include "components/UpgradeDropManagerComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"
#include <cstddef>

REGISTER_COMPONENT(DropUpgradeOnDeathComponent);

zorynth::DropUpgradeOnDeathComponent::DropUpgradeOnDeathComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DropUpgradeOnDeathComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid() || !m_transform.IsValid()) {
    Fatal("DropUpgradeOnDeathComponent::Initialize: needs health and a "
          "transform");
  }
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::DropUpgradeOnDeathComponent::Update(const GameContext &) {}

void zorynth::DropUpgradeOnDeathComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::DropUpgradeOnDeathComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
}

void zorynth::DropUpgradeOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  World &world = GetOwner().Get().GetWorld();
  const sf::Vector2f position = m_transform.Get().GetPosition();
  for (std::size_t index = 0; index < world.GetEntityCount(); index++) {
    const Handle<Entity> entity = world.GetEntity(index);
    if (!entity.IsValid()) {
      continue;
    }
    const Handle<UpgradeDropManagerComponent> manager =
        entity.Get().GetComponent<UpgradeDropManagerComponent>();
    if (!manager.IsValid()) {
      continue;
    }
    manager.Get().RegisterEnemyKill(position);
    return;
  }
}

void zorynth::DropUpgradeOnDeathComponent::SetHealth(
    Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("DropUpgradeOnDeathComponent::SetHealth: health owned by another "
          "entity");
  }
  m_health = health;
}

void zorynth::DropUpgradeOnDeathComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("DropUpgradeOnDeathComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}
