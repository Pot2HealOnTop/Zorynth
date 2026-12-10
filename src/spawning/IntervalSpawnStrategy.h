#ifndef __INTERVAL_SPAWN_STRATEGY
#define __INTERVAL_SPAWN_STRATEGY

#include "spawning/SpawnStrategy.h"

namespace zorynth {
class IntervalSpawnStrategy : public SpawnStrategy {
public:
  static constexpr float GoldenAngleDegrees = 137.5f;

  void Describe(FieldVisitor &visitor) override;
  int CountDueSpawns(sf::Time elapsed, int spawnedCount,
                     int totalCount) const override;
  sf::Angle ComputeSpawnAngle(int spawnIndex, int totalCount) const override;

  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }

  void SetCountPerSpawn(int countPerSpawn);
  int GetCountPerSpawn() const { return m_countPerSpawn; }

private:
  sf::Time m_interval = sf::seconds(1.f);
  int m_countPerSpawn = 1;
};
} // namespace zorynth

#endif // __INTERVAL_SPAWN_STRATEGY
