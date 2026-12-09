#include "assets/Skill.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

void zorynth::SkillRequirement::Describe(FieldVisitor &visitor) {
  visitor.Field("skill", Required);
}

void zorynth::Skill::Describe(FieldVisitor &visitor) {
  visitor.Field("name", Name);
  visitor.Field("description", Description);
  visitor.Field("icon", Icon);
  visitor.Field("icon_area", IconArea);
  visitor.Field("kind", Kind, SkillKindNames);
  visitor.Field("entity", Entity);
  visitor.Field("upgrade_of", UpgradeOf);
  visitor.Field("requires", Requirements, RequirementCount);
  visitor.Field("max_stacks", MaxStacks);
  if (MaxStacks <= 0) {
    Fatal("Skill::Describe: max_stacks must be positive");
  }
  if (IsUpgrade() && Kind != SkillKind::Weapon) {
    Fatal("Skill::Describe: only a weapon can be an upgrade");
  }
  if (IsUpgrade() && UpgradeOf->GetValue().Kind != SkillKind::Weapon) {
    Fatal("Skill::Describe: upgrade_of must be a weapon skill");
  }
}
