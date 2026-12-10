#ifndef __SKILL
#define __SKILL

#include "assets/AssetHandle.h"
#include "assets/DataAsset.h"
#include "assets/EntityAsset.h"
#include "assets/TextureAsset.h"
#include "core/EnumName.h"
#include <SFML/Graphics/Rect.hpp>
#include <cstdint>
#include <string>

namespace zorynth {
class FieldVisitor;
struct Skill;

using SkillAsset = DataAsset<Skill>;

enum class SkillKind : std::uint8_t { Weapon, Magic, Stat, Upgrade };

inline constexpr EnumName<SkillKind> SkillKindNames[] = {
    {"weapon", SkillKind::Weapon},
    {"magic", SkillKind::Magic},
    {"stat", SkillKind::Stat},
    {"upgrade", SkillKind::Upgrade},
};

struct SkillRequirement {
  AssetHandle<SkillAsset> Required;

  void Describe(FieldVisitor &visitor);
};

struct Skill {
  static constexpr int MaxRequirements = 4;

  std::string Name;
  std::string Description;
  AssetHandle<TextureAsset> Icon;
  sf::IntRect IconArea{};
  SkillKind Kind = SkillKind::Magic;
  AssetHandle<EntityAsset> Entity;
  AssetHandle<SkillAsset> UpgradeOf;
  SkillRequirement Requirements[MaxRequirements]{};
  int RequirementCount = 0;
  int MaxStacks = 1;

  void Describe(FieldVisitor &visitor);

  bool IsUpgrade() const { return UpgradeOf.IsValid(); }
};
} // namespace zorynth

#endif // __SKILL
