#include "assets/SkillPool.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::WeightedSkill::Describe(FieldVisitor &visitor) {
  visitor.Field("skill", Offered);
  visitor.Field("weight", Weight);
  if (Weight <= 0) {
    Fatal("WeightedSkill::Describe: weight must be positive");
  }
}

void zorynth::SkillPool::Describe(FieldVisitor &visitor) {
  visitor.Field("skills", Skills, SkillCount);
}
