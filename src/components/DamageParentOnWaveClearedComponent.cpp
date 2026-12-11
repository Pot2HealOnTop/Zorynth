#include "components/DamageParentOnWaveClearedComponent.h"
#include "components/HealthComponent.h"
#include "components/Transform.h"
#include "components/WaveSpawnerComponent.h"
#include "core/ComponentType.h"
#include "core/DamageEvent.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(DamageParentOnWaveClearedComponent);

zorynth::DamageParentOnWaveClearedComponent::DamageParentOnWaveClearedComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DamageParentOnWaveClearedComponent::Initialize(
    const GameContext &) {
  if (!m_transform.IsValid() || !m_spawner.IsValid()) {
    Fatal("DamageParentOnWaveClearedComponent::Initialize: needs a transform "
          "and a spawner");
  }
  m_spawner.Get().Subscribe(HandleOf(*this));
}

void zorynth::DamageParentOnWaveClearedComponent::Update(const GameContext &) {}

void zorynth::DamageParentOnWaveClearedComponent::CleanUp(const GameContext &) {
  if (m_spawner.IsValid()) {
    m_spawner.Get().Unsubscribe(HandleOf(*this));
  }
}

void zorynth::DamageParentOnWaveClearedComponent::Describe(
    FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  Handle<WaveSpawnerComponent> spawner = m_spawner;
  visitor.Field("spawner", spawner);
  SetSpawner(spawner);
  float maxHealthFraction = m_maxHealthFraction;
  visitor.Field("max_health_fraction", maxHealthFraction);
  SetMaxHealthFraction(maxHealthFraction);
}

void zorynth::DamageParentOnWaveClearedComponent::OnWaveCleared(
    Handle<WaveSpawnerComponent>, int) {
  const Handle<HealthComponent> health = FindParentHealth();
  if (!health.IsValid()) {
    return;
  }
  DamageEvent event;
  event.Amount = health.Get().GetMaxHealth() * m_maxHealthFraction;
  health.Get().TakeDamage(event);
}

void zorynth::DamageParentOnWaveClearedComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("DamageParentOnWaveClearedComponent::SetTransform: transform owned "
          "by another entity");
  }
  m_transform = transform;
}

void zorynth::DamageParentOnWaveClearedComponent::SetSpawner(
    Handle<WaveSpawnerComponent> spawner) {
  if (spawner.IsValid() && spawner.Get().GetOwner() != GetOwner()) {
    Fatal("DamageParentOnWaveClearedComponent::SetSpawner: spawner owned by "
          "another entity");
  }
  m_spawner = spawner;
}

void zorynth::DamageParentOnWaveClearedComponent::SetMaxHealthFraction(
    float maxHealthFraction) {
  if (maxHealthFraction < 0.f || maxHealthFraction > 1.f) {
    Fatal("DamageParentOnWaveClearedComponent::SetMaxHealthFraction: must be "
          "between 0 and 1");
  }
  m_maxHealthFraction = maxHealthFraction;
}

zorynth::Handle<zorynth::HealthComponent>
zorynth::DamageParentOnWaveClearedComponent::FindParentHealth() {
  if (!m_transform.IsValid()) {
    return {};
  }
  const Handle<Transform> parent = m_transform.Get().GetParent();
  if (!parent.IsValid()) {
    return {};
  }
  return parent.Get().GetOwner().Get().GetComponent<HealthComponent>();
}
