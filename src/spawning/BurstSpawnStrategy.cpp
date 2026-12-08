#include "spawning/BurstSpawnStrategy.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include <SFML/System/Angle.hpp>

REGISTER_POLYMORPHIC(SpawnStrategy, BurstSpawnStrategy);

void zorynth::BurstSpawnStrategy::Describe(FieldVisitor &visitor) {
  float radius = m_radius;
  visitor.Field("radius", radius);
  SetRadius(radius);
}

int zorynth::BurstSpawnStrategy::CountDueSpawns(sf::Time, int spawnedCount,
                                                int totalCount) const {
  return totalCount - spawnedCount;
}

sf::Vector2f
zorynth::BurstSpawnStrategy::ComputeSpawnOffset(int spawnIndex,
                                                int totalCount) const {
  const sf::Angle step =
      sf::degrees(360.f / static_cast<float>(totalCount > 0 ? totalCount : 1));
  return sf::Vector2f(m_radius, sf::degrees(0.f))
      .rotatedBy(step * static_cast<float>(spawnIndex));
}

void zorynth::BurstSpawnStrategy::SetRadius(float radius) {
  if (radius < 0.f) {
    Fatal("BurstSpawnStrategy::SetRadius: negative radius");
  }
  m_radius = radius;
}
