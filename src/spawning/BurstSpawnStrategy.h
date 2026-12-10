#ifndef __BURST_SPAWN_STRATEGY
#define __BURST_SPAWN_STRATEGY

#include "spawning/SpawnStrategy.h"

namespace zorynth {
class BurstSpawnStrategy : public SpawnStrategy {
public:
  void Describe(FieldVisitor &visitor) override;
  int CountDueSpawns(sf::Time elapsed, int spawnedCount,
                     int totalCount) const override;
  sf::Angle ComputeSpawnAngle(int spawnIndex, int totalCount) const override;
};
} // namespace zorynth

#endif // __BURST_SPAWN_STRATEGY
