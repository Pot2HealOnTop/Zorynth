#include "spawning/BurstSpawnStrategy.h"
#include "core/FieldVisitor.h"
#include <SFML/System/Angle.hpp>

REGISTER_POLYMORPHIC(SpawnStrategy, BurstSpawnStrategy);

void zorynth::BurstSpawnStrategy::Describe(FieldVisitor &) {}

int zorynth::BurstSpawnStrategy::CountDueSpawns(sf::Time, int spawnedCount,
                                                int totalCount) const {
  return totalCount - spawnedCount;
}

sf::Angle zorynth::BurstSpawnStrategy::ComputeSpawnAngle(int spawnIndex,
                                                         int totalCount) const {
  const sf::Angle step =
      sf::degrees(360.f / static_cast<float>(totalCount > 0 ? totalCount : 1));
  return step * static_cast<float>(spawnIndex);
}
