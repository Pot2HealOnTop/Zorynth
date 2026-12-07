#include "components/SpawnOnDeathComponent.h"
#include "components/HealthComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/World.h"

REGISTER_COMPONENT(SpawnOnDeathComponent);

zorynth::SpawnOnDeathComponent::SpawnOnDeathComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SpawnOnDeathComponent::Initialize(const GameContext &) {
  if (!m_health.IsValid()) {
    Fatal("SpawnOnDeathComponent::Initialize: no health to listen to");
  }
  m_health.Get().Subscribe(HandleOf(*this));
}

void zorynth::SpawnOnDeathComponent::Update(const GameContext &) {}

void zorynth::SpawnOnDeathComponent::CleanUp(const GameContext &) {
  if (m_health.IsValid()) {
    m_health.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::SpawnOnDeathComponent::Describe(FieldVisitor &visitor) {
  Handle<HealthComponent> health = m_health;
  visitor.Field("health", health);
  SetHealth(health);
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("entity", m_entity);
}

void zorynth::SpawnOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  if (!m_entity.IsValid()) {
    return;
  }
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_entity);
  PlaceAtDeathPosition(spawned);
}

void zorynth::SpawnOnDeathComponent::SetHealth(Handle<HealthComponent> health) {
  if (health.IsValid() && health.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnOnDeathComponent::SetHealth: health owned by another entity");
  }
  m_health = health;
}

void zorynth::SpawnOnDeathComponent::SetTransform(Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnOnDeathComponent::SetTransform: transform owned by another "
          "entity");
  }
  m_transform = transform;
}

void zorynth::SpawnOnDeathComponent::PlaceAtDeathPosition(
    Handle<Entity> spawned) const {
  if (!m_transform.IsValid()) {
    return;
  }
  const Handle<Transform> spawnedTransform =
      spawned.Get().GetComponent<Transform>();
  if (!spawnedTransform.IsValid()) {
    Fatal("SpawnOnDeathComponent::PlaceAtDeathPosition: the spawned entity "
          "has no transform to place");
  }
  spawnedTransform.Get().SetPosition(m_transform.Get().GetPosition());
}
