#ifndef __ENTITY_WAVE
#define __ENTITY_WAVE

#include "assets/AssetHandle.h"
#include "assets/DataAsset.h"
#include "assets/EntityAsset.h"
#include "spawning/SpawnStrategy.h"
#include <memory>

namespace zorynth {
class FieldVisitor;

struct WaveGroup {
  AssetHandle<EntityAsset> Entity;
  int Count = 1;

  void Describe(FieldVisitor &visitor);
};

struct EntityWave {
  static constexpr int MaxGroups = 8;

  WaveGroup Groups[MaxGroups]{};
  int GroupCount = 0;
  std::unique_ptr<SpawnStrategy> Strategy;

  void Describe(FieldVisitor &visitor);
  int CountEntities() const;
  const AssetHandle<EntityAsset> &FindEntity(int spawnIndex) const;
};

using EntityWaveAsset = DataAsset<EntityWave>;
} // namespace zorynth

#endif // __ENTITY_WAVE
