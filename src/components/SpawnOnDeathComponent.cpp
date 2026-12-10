#include "components/SpawnOnDeathComponent.h"
#include "components/HealthComponent.h"
#include "components/PlayerHealthPublisherComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/World.h"
#include <cstddef>

REGISTER_COMPONENT(SpawnOnDeathComponent);

namespace {
constexpr float MaxHealthPackDropChance = 0.25f;

zorynth::Handle<zorynth::HealthComponent>
FindPlayerHealth(zorynth::World &world) {
  for (std::size_t index = 0; index < world.GetEntityCount(); index++) {
    const zorynth::Handle<zorynth::Entity> entity = world.GetEntity(index);
    if (!entity.IsValid()) {
      continue;
    }
    const zorynth::Handle<zorynth::PlayerHealthPublisherComponent> publisher =
        entity.Get().GetComponent<zorynth::PlayerHealthPublisherComponent>();
    if (!publisher.IsValid()) {
      continue;
    }
    const zorynth::Handle<zorynth::HealthComponent> health =
        publisher.Get().GetHealth();
    if (health.IsValid()) {
      return health;
    }
  }
  return {};
}
} // namespace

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
  visitor.Field("health_pack", m_healthPack);
}

void zorynth::SpawnOnDeathComponent::OnDeath(Handle<HealthComponent>) {
  if (m_entity.IsValid()) {
    const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_entity);
    PlaceAtDeathPosition(spawned);
  }
  TrySpawnHealthPack();
}

void zorynth::SpawnOnDeathComponent::TrySpawnHealthPack() {
  if (!m_healthPack.IsValid()) {
    return;
  }
  World &world = GetOwner().Get().GetWorld();
  const Handle<HealthComponent> playerHealth = FindPlayerHealth(world);
  if (!playerHealth.IsValid()) {
    return;
  }
  const float maxHealth = playerHealth.Get().GetMaxHealth();
  if (maxHealth <= 0.f) {
    Fatal("SpawnOnDeathComponent::TrySpawnHealthPack: player max health must "
          "be positive");
  }
  const float currentHealth = playerHealth.Get().GetHealth();
  if (currentHealth >= maxHealth) {
    return;
  }
  const float missingHealthRatio = (maxHealth - currentHealth) / maxHealth;
  const float dropChance = missingHealthRatio * MaxHealthPackDropChance;
  if (world.GetRandom().NextFloat(0.f, 1.f) >= dropChance) {
    return;
  }
  const Handle<Entity> spawned = world.Spawn(m_healthPack);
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
  if (!spawned.IsValid()) {
    Fatal("SpawnOnDeathComponent::PlaceAtDeathPosition: failed to spawn "
          "entity");
  }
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
