#include "assets/EntityWave.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::WaveGroup::Describe(FieldVisitor &visitor) {
  visitor.Field("entity", Entity);
  visitor.Field("count", Count);
  if (Count < 0) {
    Fatal("WaveGroup::Describe: count must not be negative");
  }
}

void zorynth::EntityWave::Describe(FieldVisitor &visitor) {
  visitor.Field("groups", Groups, GroupCount);
  visitor.Field("strategy", Strategy);
}

int zorynth::EntityWave::CountEntities() const {
  int count = 0;
  for (int index = 0; index < GroupCount; index++) {
    count += Groups[index].Count;
  }
  return count;
}

const zorynth::AssetHandle<zorynth::EntityAsset> &
zorynth::EntityWave::FindEntity(int spawnIndex) const {
  int remaining = spawnIndex;
  for (int index = 0; index < GroupCount; index++) {
    if (remaining < Groups[index].Count) {
      return Groups[index].Entity;
    }
    remaining -= Groups[index].Count;
  }
  Fatal("EntityWave::FindEntity: spawn index out of range");
}
