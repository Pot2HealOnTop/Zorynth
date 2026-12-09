#include "components/SkillChoiceComponent.h"
#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RandomGenerator.h"

REGISTER_COMPONENT(SkillChoiceComponent);

void zorynth::SkillPoolEntry::Describe(FieldVisitor &visitor) {
  visitor.Field("skill", Offered);
}

zorynth::SkillChoiceComponent::SkillChoiceComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SkillChoiceComponent::Initialize(const GameContext &context) {
  if (!m_experience.IsValid()) {
    Fatal("SkillChoiceComponent::Initialize: no experience to listen to");
  }
  m_onOffer.Bind(context.DataSources);
  m_experience.Get().Subscribe(HandleOf(*this));
}

void zorynth::SkillChoiceComponent::Update(const GameContext &context) {
  if (m_offeredCount > 0 || m_pendingOfferCount == 0) {
    return;
  }
  m_pendingOfferCount--;
  DrawOffer(context.Random);
  if (m_offeredCount > 0) {
    m_onOffer.Enqueue(context.Commands, HandleOf(*this));
  }
}

void zorynth::SkillChoiceComponent::CleanUp(const GameContext &) {
  if (m_experience.IsValid()) {
    m_experience.Get().Unsubscribe(HandleOf(*this));
  }
  m_onOffer.Unbind();
}

void zorynth::SkillChoiceComponent::Describe(FieldVisitor &visitor) {
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
  AssetHandle<SkillAsset> weapon = m_weapon;
  visitor.Field("weapon", weapon);
  SetWeapon(weapon);
  visitor.Field("skills", m_pool, m_poolCount);
  visitor.Field("on_offer", m_onOffer);
}

void zorynth::SkillChoiceComponent::OnLevelUp(Handle<ExperienceComponent>,
                                              int) {
  m_pendingOfferCount++;
}

void zorynth::SkillChoiceComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("SkillChoiceComponent::SetExperience: experience owned by another "
          "entity");
  }
  m_experience = experience;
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

const zorynth::AssetHandle<zorynth::SkillAsset> &
zorynth::SkillChoiceComponent::GetOffered(int index) const {
  if (index < 0 || index >= m_offeredCount) {
    Fatal("SkillChoiceComponent::GetOffered: index out of range");
  }
  return m_offered[index];
}

void zorynth::SkillChoiceComponent::Choose(int index) {
  const AssetHandle<SkillAsset> chosen = GetOffered(index);
  ClearOffer();
  Acquire(chosen);
}

int zorynth::SkillChoiceComponent::CollectEligiblePoolIndices(
    int (&indices)[MaxPoolSkills]) const {
  int count = 0;
  for (int index = 0; index < m_poolCount; index++) {
    if (IsEligible(m_pool[index].Offered)) {
      indices[count] = index;
      count++;
    }
  }
  return count;
}

void zorynth::SkillChoiceComponent::DrawOffer(RandomGenerator &random) {
  int eligible[MaxPoolSkills]{};
  const int eligibleCount = CollectEligiblePoolIndices(eligible);
  ClearOffer();
  for (int slot = 0; slot < MaxOfferedSkills && slot < eligibleCount; slot++) {
    const int picked = random.NextInt(slot, eligibleCount - 1);
    const int poolIndex = eligible[picked];
    eligible[picked] = eligible[slot];
    eligible[slot] = poolIndex;
    m_offered[slot] = m_pool[poolIndex].Offered;
    m_offeredCount++;
  }
}

void zorynth::SkillChoiceComponent::ClearOffer() {
  for (int index = 0; index < m_offeredCount; index++) {
    m_offered[index].Reset();
  }
  m_offeredCount = 0;
}
