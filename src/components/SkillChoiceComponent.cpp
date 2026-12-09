#include "components/SkillChoiceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"

REGISTER_COMPONENT(SkillChoiceComponent);

zorynth::SkillChoiceComponent::SkillChoiceComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SkillChoiceComponent::Initialize(const GameContext &) {}

void zorynth::SkillChoiceComponent::Update(const GameContext &) {}

void zorynth::SkillChoiceComponent::CleanUp(const GameContext &) {}

void zorynth::SkillChoiceComponent::Describe(FieldVisitor &visitor) {
  AssetHandle<SkillAsset> weapon = m_weapon;
  visitor.Field("weapon", weapon);
  SetWeapon(weapon);
}

void zorynth::SkillChoiceComponent::SetWeapon(AssetHandle<SkillAsset> weapon) {
  if (weapon.IsValid() && weapon->GetValue().Kind != SkillKind::Weapon) {
    Fatal("SkillChoiceComponent::SetWeapon: skill is not a weapon");
  }
  m_weapon = weapon;
}

const zorynth::AssetHandle<zorynth::SkillAsset> &
zorynth::SkillChoiceComponent::GetOwnedPassive(int index) const {
  if (index < 0 || index >= m_ownedPassiveCount) {
    Fatal("SkillChoiceComponent::GetOwnedPassive: index out of range");
  }
  return m_ownedPassives[index].Passive;
}

int zorynth::SkillChoiceComponent::GetStackCount(
    const AssetHandle<SkillAsset> &skill) const {
  const int index = FindOwnedPassive(skill);
  if (index < 0) {
    return 0;
  }
  return m_ownedPassives[index].StackCount;
}

void zorynth::SkillChoiceComponent::Acquire(AssetHandle<SkillAsset> skill) {
  if (!skill.IsValid()) {
    Fatal("SkillChoiceComponent::Acquire: skill is invalid");
  }
  if (skill->GetValue().Kind == SkillKind::Weapon) {
    SetWeapon(skill);
    return;
  }
  AddOwnedPassive(skill);
}

bool zorynth::SkillChoiceComponent::Owns(
    const AssetHandle<SkillAsset> &skill) const {
  if (!skill.IsValid()) {
    return false;
  }
  return IsInWeaponLineage(skill) || FindOwnedPassive(skill) >= 0;
}

bool zorynth::SkillChoiceComponent::IsEligible(
    const AssetHandle<SkillAsset> &skill) const {
  if (!skill.IsValid() || !OwnsRequirements(skill->GetValue())) {
    return false;
  }
  if (skill->GetValue().Kind == SkillKind::Weapon) {
    return IsWeaponEligible(skill);
  }
  return true;
}

bool zorynth::SkillChoiceComponent::HoldsUpgradedWeapon() const {
  return m_weapon.IsValid() && m_weapon->GetValue().IsUpgrade();
}

bool zorynth::SkillChoiceComponent::IsInWeaponLineage(
    const AssetHandle<SkillAsset> &skill) const {
  const AssetHandle<SkillAsset> *weapon = &m_weapon;
  while (weapon->IsValid()) {
    if (*weapon == skill) {
      return true;
    }
    weapon = &(*weapon)->GetValue().UpgradeOf;
  }
  return false;
}

int zorynth::SkillChoiceComponent::FindOwnedPassive(
    const AssetHandle<SkillAsset> &skill) const {
  for (int index = 0; index < m_ownedPassiveCount; index++) {
    if (m_ownedPassives[index].Passive == skill) {
      return index;
    }
  }
  return -1;
}

bool zorynth::SkillChoiceComponent::OwnsRequirements(const Skill &skill) const {
  for (int index = 0; index < skill.RequirementCount; index++) {
    if (!Owns(skill.Requirements[index].Required)) {
      return false;
    }
  }
  return true;
}

bool zorynth::SkillChoiceComponent::IsWeaponEligible(
    const AssetHandle<SkillAsset> &skill) const {
  const Skill &weapon = skill->GetValue();
  if (weapon.IsUpgrade()) {
    return m_weapon == weapon.UpgradeOf;
  }
  return m_weapon != skill && !HoldsUpgradedWeapon();
}

void zorynth::SkillChoiceComponent::AddOwnedPassive(
    AssetHandle<SkillAsset> skill) {
  const int index = FindOwnedPassive(skill);
  if (index >= 0) {
    m_ownedPassives[index].StackCount++;
    return;
  }
  if (m_ownedPassiveCount >= MaxOwnedPassives) {
    Fatal("SkillChoiceComponent::AddOwnedPassive: passive capacity exceeded");
  }
  m_ownedPassives[m_ownedPassiveCount] = OwnedPassive{skill, 1};
  m_ownedPassiveCount++;
}
