#ifndef __BURST_SPAWN_STRATEGY
#define __BURST_SPAWN_STRATEGY

#include "spawning/SpawnStrategy.h"

namespace zorynth {
class BurstSpawnStrategy : public SpawnStrategy {
public:
  void Describe(FieldVisitor &visitor) override;
  int CountDueSpawns(sf::Time elapsed, int spawnedCount,
                     int totalCount) const override;
  sf::Vector2f ComputeSpawnOffset(int spawnIndex,
                                  int totalCount) const override;

  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }

private:
  float m_radius = 0.f;
};
} // namespace zorynth

#endif // __BURST_SPAWN_STRATEGY
