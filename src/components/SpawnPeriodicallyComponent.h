#ifndef __SPAWN_PERIODICALLY_COMPONENT
#define __SPAWN_PERIODICALLY_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class RandomGenerator;
class Transform;

class SpawnPeriodicallyComponent : public Component {
public:
  explicit SpawnPeriodicallyComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }
  void SetTarget(Handle<const Transform> target) { m_target = target; }
  Handle<const Transform> GetTarget() const { return m_target; }
  void SetTargetRadius(float targetRadius);
  float GetTargetRadius() const { return m_targetRadius; }

private:
  void Spawn(RandomGenerator &random);
  sf::Vector2f ComputeSpawnPosition(RandomGenerator &random) const;
  void ApplyIntervalStat();

  Handle<Transform> m_transform;
  Handle<const Transform> m_target;
  float m_targetRadius = 0.f;
  AssetHandle<EntityAsset> m_entity;
  sf::Time m_interval = sf::seconds(30.f);
  sf::Time m_baseInterval = sf::seconds(30.f);
  sf::Time m_elapsed = sf::Time::Zero;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __SPAWN_PERIODICALLY_COMPONENT
