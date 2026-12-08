#ifndef __SPAWN_STRATEGY
#define __SPAWN_STRATEGY

#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class FieldVisitor;

class SpawnStrategy {
public:
  SpawnStrategy();
  virtual ~SpawnStrategy();

  virtual void Describe(FieldVisitor &visitor) = 0;
  virtual int CountDueSpawns(sf::Time elapsed, int spawnedCount,
                             int totalCount) const = 0;
  virtual sf::Vector2f ComputeSpawnOffset(int spawnIndex,
                                          int totalCount) const = 0;
};
} // namespace zorynth

#endif // __SPAWN_STRATEGY
