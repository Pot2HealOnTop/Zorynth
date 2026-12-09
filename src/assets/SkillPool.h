#ifndef __SKILL_POOL
#define __SKILL_POOL

#include "assets/AssetHandle.h"
#include "assets/DataAsset.h"
#include "assets/Skill.h"

namespace zorynth {
class FieldVisitor;

struct WeightedSkill {
  AssetHandle<SkillAsset> Offered;
  int Weight = 1;

  void Describe(FieldVisitor &visitor);
};

struct SkillPool {
  static constexpr int MaxSkills = 32;

  WeightedSkill Skills[MaxSkills]{};
  int SkillCount = 0;

  void Describe(FieldVisitor &visitor);
};

using SkillPoolAsset = DataAsset<SkillPool>;
} // namespace zorynth

#endif // __SKILL_POOL
