#include "components/SpawnPeriodicallyComponent.h"
#include "components/StatsComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RandomGenerator.h"
#include "core/World.h"
#include <cmath>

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
  Spawn(context.Random);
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
  Handle<const Transform> target = m_target;
  visitor.Field("target", target);
  SetTarget(target);
  float targetRadius = m_targetRadius;
  visitor.Field("target_radius", targetRadius);
  SetTargetRadius(targetRadius);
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

void zorynth::SpawnPeriodicallyComponent::SetTargetRadius(float targetRadius) {
  if (targetRadius < 0.f) {
    Fatal("SpawnPeriodicallyComponent::SetTargetRadius: negative radius");
  }
  m_targetRadius = targetRadius;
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

sf::Vector2f zorynth::SpawnPeriodicallyComponent::ComputeSpawnPosition(
    RandomGenerator &random) const {
  if (!m_target.IsValid()) {
    return m_transform.Get().GetPosition();
  }
  const float distance = m_targetRadius * std::sqrt(random.NextFloat(0.f, 1.f));
  const sf::Angle angle = sf::degrees(random.NextFloat(0.f, 360.f));
  return m_target.Get().GetPosition() + sf::Vector2f{distance, angle};
}

void zorynth::SpawnPeriodicallyComponent::Spawn(RandomGenerator &random) {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(m_entity);
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("SpawnPeriodicallyComponent::Spawn: the spawned entity has no "
          "transform");
  }
  transform.Get().SetPosition(ComputeSpawnPosition(random));
}
