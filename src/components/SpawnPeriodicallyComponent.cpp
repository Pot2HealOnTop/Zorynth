#include "components/SpawnPeriodicallyComponent.h"
#include "components/StatsComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/World.h"

REGISTER_COMPONENT(SpawnPeriodicallyComponent);

namespace {
constexpr float MinIntervalSeconds = 0.1f;
} // namespace

zorynth::SpawnPeriodicallyComponent::SpawnPeriodicallyComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SpawnPeriodicallyComponent::Initialize(const GameContext &) {
  if (!m_transform.IsValid() || !m_entity.IsValid()) {
    Fatal("SpawnPeriodicallyComponent::Initialize: needs a transform and an "
          "entity to spawn");
  }
  m_elapsed = sf::Time::Zero;
  m_baseInterval = m_interval;
  m_watcher.Reset();
}

void zorynth::SpawnPeriodicallyComponent::Update(const GameContext &context) {
  ApplyIntervalStat();
  m_elapsed += context.ElapsedTime;
  if (m_elapsed < m_interval) {
    return;
  }
  m_elapsed -= m_interval;
  SpawnAtTransform();
}

void zorynth::SpawnPeriodicallyComponent::CleanUp(const GameContext &) {
  m_watcher.Reset();
}

void zorynth::SpawnPeriodicallyComponent::Describe(FieldVisitor &visitor) {
  Handle<Transform> transform = m_transform;
  visitor.Field("transform", transform);
  SetTransform(transform);
  visitor.Field("entity", m_entity);
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
}

void zorynth::SpawnPeriodicallyComponent::SetTransform(
    Handle<Transform> transform) {
  if (transform.IsValid() && transform.Get().GetOwner() != GetOwner()) {
    Fatal("SpawnPeriodicallyComponent::SetTransform: transform owned by "
          "another entity");
  }
  m_transform = transform;
}

void zorynth::SpawnPeriodicallyComponent::SetInterval(sf::Time interval) {
  if (interval <= sf::Time::Zero) {
    Fatal("SpawnPeriodicallyComponent::SetInterval: interval must be "
          "positive");
  }
  m_interval = interval;
}

void zorynth::SpawnPeriodicallyComponent::ApplyIntervalStat() {
  const StatsComponent *stats = m_watcher.FindChange(GetOwner().Get());
  if (stats == nullptr) {
    return;
  }
  const float seconds =
      stats->Apply(Stat::SpawnInterval, m_baseInterval.asSeconds());
  SetInterval(
      sf::seconds(seconds > MinIntervalSeconds ? seconds : MinIntervalSeconds));
}

void zorynth::SpawnPeriodicallyComponent::SpawnAtTransform() {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_entity);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("SpawnPeriodicallyComponent::SpawnAtTransform: the spawned entity "
          "has no transform");
  }
  transform.Get().SetPosition(m_transform.Get().GetPosition());
}
