#ifndef __SKILL_CHOICE_COMPONENT
#define __SKILL_CHOICE_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/Skill.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
struct OwnedPassive {
  AssetHandle<SkillAsset> Passive;
  int StackCount = 0;
};

class SkillChoiceComponent : public Component {
public:
  static constexpr int MaxOwnedPassives = 32;

  explicit SkillChoiceComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetWeapon(AssetHandle<SkillAsset> weapon);
  const AssetHandle<SkillAsset> &GetWeapon() const { return m_weapon; }

  int GetOwnedPassiveCount() const { return m_ownedPassiveCount; }
  const AssetHandle<SkillAsset> &GetOwnedPassive(int index) const;
  int GetStackCount(const AssetHandle<SkillAsset> &skill) const;

  void Acquire(AssetHandle<SkillAsset> skill);
  bool Owns(const AssetHandle<SkillAsset> &skill) const;
  bool IsEligible(const AssetHandle<SkillAsset> &skill) const;

private:
  bool HoldsUpgradedWeapon() const;
  bool IsInWeaponLineage(const AssetHandle<SkillAsset> &skill) const;
  int FindOwnedPassive(const AssetHandle<SkillAsset> &skill) const;
  bool OwnsRequirements(const Skill &skill) const;
  bool IsWeaponEligible(const AssetHandle<SkillAsset> &skill) const;
  void AddOwnedPassive(AssetHandle<SkillAsset> skill);

  AssetHandle<SkillAsset> m_weapon;
  OwnedPassive m_ownedPassives[MaxOwnedPassives]{};
  int m_ownedPassiveCount = 0;
};
} // namespace zorynth

#endif // __SKILL_CHOICE_COMPONENT
