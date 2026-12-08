#include "spawning/IntervalSpawnStrategy.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include <SFML/System/Angle.hpp>

REGISTER_POLYMORPHIC(SpawnStrategy, IntervalSpawnStrategy);

void zorynth::IntervalSpawnStrategy::Describe(FieldVisitor &visitor) {
  sf::Time interval = m_interval;
  visitor.Field("interval", interval);
  SetInterval(interval);
  int countPerSpawn = m_countPerSpawn;
  visitor.Field("count_per_spawn", countPerSpawn);
  SetCountPerSpawn(countPerSpawn);
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
}

int zorynth::IntervalSpawnStrategy::CountDueSpawns(sf::Time elapsed,
                                                   int spawnedCount,
                                                   int totalCount) const {
  const int spawnCount = static_cast<int>(elapsed / m_interval) + 1;
  const int dueCount = spawnCount * m_countPerSpawn;
  const int cappedCount = dueCount < totalCount ? dueCount : totalCount;
  return cappedCount > spawnedCount ? cappedCount - spawnedCount : 0;
}

sf::Vector2f zorynth::IntervalSpawnStrategy::ComputeSpawnOffset(int spawnIndex,
                                                                int) const {
  return sf::Vector2f(m_radius, sf::degrees(0.f))
      .rotatedBy(sf::degrees(GoldenAngleDegrees) *
                 static_cast<float>(spawnIndex));
}

void zorynth::IntervalSpawnStrategy::SetInterval(sf::Time interval) {
  if (interval <= sf::Time::Zero) {
    Fatal("IntervalSpawnStrategy::SetInterval: interval must be positive");
  }
  m_interval = interval;
}

void zorynth::IntervalSpawnStrategy::SetCountPerSpawn(int countPerSpawn) {
  if (countPerSpawn <= 0) {
    Fatal("IntervalSpawnStrategy::SetCountPerSpawn: count must be positive");
  }
  m_countPerSpawn = countPerSpawn;
}

void zorynth::IntervalSpawnStrategy::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("IntervalSpawnStrategy::SetRadius: negative radius");
  }
  m_radius = radius;
}
