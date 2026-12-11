#include "components/SkillChoiceComponent.h"
#include "audio/SoundManager.h"
#include "components/ExperienceComponent.h"
#include "components/Transform.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"
#include "core/RandomGenerator.h"
#include "core/World.h"
#include "data/DataSourceRegistry.h"
#include "data/SkillDataSourceKeys.h"

REGISTER_COMPONENT(SkillChoiceComponent);

namespace {
constexpr int NoChoice = -1;

constexpr int OfferSlotCount = zorynth::SkillChoiceComponent::MaxOfferedSkills;

constexpr zorynth::DataSourceKey<std::string> OfferNameKeys[OfferSlotCount] = {
    zorynth::SkillOffer0Name, zorynth::SkillOffer1Name,
    zorynth::SkillOffer2Name};

constexpr zorynth::DataSourceKey<std::string>
    OfferDescriptionKeys[OfferSlotCount] = {zorynth::SkillOffer0Description,
                                            zorynth::SkillOffer1Description,
                                            zorynth::SkillOffer2Description};

constexpr zorynth::DataSourceKey<zorynth::AssetHandle<zorynth::TextureAsset>>
    OfferIconKeys[OfferSlotCount] = {zorynth::SkillOffer0Icon,
                                     zorynth::SkillOffer1Icon,
                                     zorynth::SkillOffer2Icon};

constexpr zorynth::DataSourceKey<sf::IntRect>
    OfferIconAreaKeys[OfferSlotCount] = {zorynth::SkillOffer0IconArea,
                                         zorynth::SkillOffer1IconArea,
                                         zorynth::SkillOffer2IconArea};

constexpr zorynth::DataSourceKey<bool> OfferVisibleKeys[OfferSlotCount] = {
    zorynth::SkillOffer0Visible, zorynth::SkillOffer1Visible,
    zorynth::SkillOffer2Visible};
} // namespace

zorynth::SkillChoiceComponent::SkillChoiceComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::SkillChoiceComponent::Initialize(const GameContext &context) {
  if (!m_experience.IsValid()) {
    Fatal("SkillChoiceComponent::Initialize: no experience to listen to");
  }
  if (!m_pool.IsValid()) {
    Fatal("SkillChoiceComponent::Initialize: no skill pool to draw from");
  }
  if (m_weapon.IsValid()) {
    ReplaceWeaponEntity();
  }
  m_onOffer.Bind(context.DataSources);
  for (int slot = 0; slot < MaxOfferedSkills; slot++) {
    m_offerNameSources[slot] =
        context.DataSources.AcquireValue(OfferNameKeys[slot]);
    m_offerDescriptionSources[slot] =
        context.DataSources.AcquireValue(OfferDescriptionKeys[slot]);
    m_offerIconSources[slot] =
        context.DataSources.AcquireValue(OfferIconKeys[slot]);
    m_offerIconAreaSources[slot] =
        context.DataSources.AcquireValue(OfferIconAreaKeys[slot]);
    m_offerVisibleSources[slot] =
        context.DataSources.AcquireValue(OfferVisibleKeys[slot]);
  }
  PublishOffer();
  m_chosenSource = context.DataSources.AcquireValue(SkillOfferChosen);
  m_chosenSource->Set(NoChoice);
  m_experience.Get().Subscribe(HandleOf(*this));
}

void zorynth::SkillChoiceComponent::Update(const GameContext &context) {
  if (ApplyPendingChoice() && m_chooseSound.IsValid()) {
    context.Sounds.Play(m_chooseSound);
  }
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
  for (int slot = 0; slot < MaxOfferedSkills; slot++) {
    m_offerNameSources[slot].Reset();
    m_offerDescriptionSources[slot].Reset();
    m_offerIconSources[slot].Reset();
    m_offerIconAreaSources[slot].Reset();
    m_offerVisibleSources[slot].Reset();
  }
  m_chosenSource.Reset();
  DestroyPassiveEntities();
  DestroyWeaponEntity();
}

void zorynth::SkillChoiceComponent::Describe(FieldVisitor &visitor) {
  Handle<ExperienceComponent> experience = m_experience;
  visitor.Field("experience", experience);
  SetExperience(experience);
  Handle<Transform> parent = m_parent;
  visitor.Field("parent", parent);
  SetParent(parent);
  AssetHandle<SkillAsset> weapon = m_weapon;
  visitor.Field("weapon", weapon);
  SetWeapon(weapon);
  visitor.Field("pool", m_pool);
  visitor.Field("on_offer", m_onOffer);
  visitor.Field("choose_sound", m_chooseSound);
}

void zorynth::SkillChoiceComponent::OnLevelUp(Handle<ExperienceComponent>,
                                              int) {
  RequestOffer();
}

void zorynth::SkillChoiceComponent::SetExperience(
    Handle<ExperienceComponent> experience) {
  if (experience.IsValid() && experience.Get().GetOwner() != GetOwner()) {
    Fatal("SkillChoiceComponent::SetExperience: experience owned by another "
          "entity");
  }
  m_experience = experience;
}

void zorynth::SkillChoiceComponent::SetParent(Handle<Transform> parent) {
  if (parent.IsValid() && parent.Get().GetOwner() != GetOwner()) {
    Fatal("SkillChoiceComponent::SetParent: parent owned by another entity");
  }
  m_parent = parent;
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
  int stackCount = 0;
  for (int index = 0; index < m_ownedPassiveCount; index++) {
    if (m_ownedPassives[index].Passive == skill) {
      stackCount++;
    }
  }
  return stackCount;
}

void zorynth::SkillChoiceComponent::Acquire(AssetHandle<SkillAsset> skill) {
  if (!skill.IsValid()) {
    Fatal("SkillChoiceComponent::Acquire: skill is invalid");
  }
  const Skill &value = skill->GetValue();
  if (!value.Entity.IsValid()) {
    Fatal("SkillChoiceComponent::Acquire: skill '" + value.Name +
          "' has no entity");
  }
  if (value.Kind == SkillKind::Weapon) {
    SetWeapon(skill);
    ReplaceWeaponEntity();
    return;
  }
  if (GetStackCount(skill) >= value.MaxStacks) {
    Fatal("SkillChoiceComponent::Acquire: skill '" + value.Name +
          "' is already at its max stacks");
  }
  AddOwnedPassive(skill, SpawnLinked(value.Entity));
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
  return GetStackCount(skill) < skill->GetValue().MaxStacks;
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
    AssetHandle<SkillAsset> skill, Handle<Entity> spawned) {
  if (m_ownedPassiveCount >= MaxOwnedPassives) {
    Fatal("SkillChoiceComponent::AddOwnedPassive: passive capacity exceeded");
  }
  m_ownedPassives[m_ownedPassiveCount] = OwnedPassive{skill, spawned};
  m_ownedPassiveCount++;
}

zorynth::Handle<zorynth::Entity> zorynth::SkillChoiceComponent::SpawnLinked(
    const AssetHandle<EntityAsset> &entity) {
  const Handle<Entity> spawned = GetOwner().Get().GetWorld().Spawn(entity);
  if (!m_parent.IsValid()) {
    return spawned;
  }
  const Handle<Transform> transform = spawned.Get().GetComponent<Transform>();
  if (!transform.IsValid()) {
    Fatal("SkillChoiceComponent::SpawnLinked: the skill entity has no "
          "transform to attach");
  }
  transform.Get().SetParent(m_parent, false);
  return spawned;
}

void zorynth::SkillChoiceComponent::DestroyPassiveEntities() {
  for (int index = 0; index < m_ownedPassiveCount; index++) {
    Handle<Entity> &spawned = m_ownedPassives[index].Spawned;
    if (spawned.IsValid()) {
      spawned.Get().Destroy();
    }
    spawned.Reset();
  }
}

void zorynth::SkillChoiceComponent::ReplaceWeaponEntity() {
  const Skill &weapon = m_weapon->GetValue();
  if (!weapon.Entity.IsValid()) {
    Fatal("SkillChoiceComponent::ReplaceWeaponEntity: weapon '" + weapon.Name +
          "' has no entity");
  }
  DestroyWeaponEntity();
  m_weaponEntity = SpawnLinked(weapon.Entity);
}

void zorynth::SkillChoiceComponent::DestroyWeaponEntity() {
  if (m_weaponEntity.IsValid()) {
    m_weaponEntity.Get().Destroy();
  }
  m_weaponEntity.Reset();
}

bool zorynth::SkillChoiceComponent::ApplyPendingChoice() {
  if (m_offeredCount == 0 || !m_chosenSource.IsValid() ||
      m_chosenSource->GetValue() == NoChoice) {
    return false;
  }
  const int chosen = m_chosenSource->GetValue();
  m_chosenSource->Set(NoChoice);
  Choose(chosen);
  return true;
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
  PublishOffer();
  Acquire(chosen);
}

int zorynth::SkillChoiceComponent::CollectEligiblePoolIndices(
    int (&indices)[SkillPool::MaxSkills]) const {
  const SkillPool &pool = m_pool->GetValue();
  int count = 0;
  for (int index = 0; index < pool.SkillCount; index++) {
    if (IsEligible(pool.Skills[index].Offered)) {
      indices[count] = index;
      count++;
    }
  }
  return count;
}

int zorynth::SkillChoiceComponent::PickWeighted(
    const int (&indices)[SkillPool::MaxSkills], int count,
    RandomGenerator &random) const {
  const SkillPool &pool = m_pool->GetValue();
  int totalWeight = 0;
  for (int index = 0; index < count; index++) {
    totalWeight += pool.Skills[indices[index]].Weight;
  }
  int roll = random.NextInt(0, totalWeight - 1);
  for (int index = 0; index < count; index++) {
    roll -= pool.Skills[indices[index]].Weight;
    if (roll < 0) {
      return index;
    }
  }
  return count - 1;
}

void zorynth::SkillChoiceComponent::DrawOffer(RandomGenerator &random) {
  int eligible[SkillPool::MaxSkills]{};
  int eligibleCount = CollectEligiblePoolIndices(eligible);
  ClearOffer();
  for (int slot = 0; slot < MaxOfferedSkills && eligibleCount > 0; slot++) {
    int candidates[SkillPool::MaxSkills]{};
    const int candidateCount =
        CollectOfferCandidates(eligible, eligibleCount, candidates);
    const int poolIndex =
        candidates[PickWeighted(candidates, candidateCount, random)];
    m_offered[slot] = m_pool->GetValue().Skills[poolIndex].Offered;
    m_offeredCount++;
    RemovePoolIndex(eligible, eligibleCount, poolIndex);
  }
  PublishOffer();
}

int zorynth::SkillChoiceComponent::CollectOfferCandidates(
    const int (&eligible)[SkillPool::MaxSkills], int eligibleCount,
    int (&candidates)[SkillPool::MaxSkills]) const {
  const SkillPool &pool = m_pool->GetValue();
  int count = 0;
  for (int index = 0; index < eligibleCount; index++) {
    const SkillKind kind =
        pool.Skills[eligible[index]].Offered->GetValue().Kind;
    if (!IsKindOffered(kind)) {
      candidates[count] = eligible[index];
      count++;
    }
  }
  if (count > 0) {
    return count;
  }
  for (int index = 0; index < eligibleCount; index++) {
    candidates[index] = eligible[index];
  }
  return eligibleCount;
}

bool zorynth::SkillChoiceComponent::IsKindOffered(SkillKind kind) const {
  for (int index = 0; index < m_offeredCount; index++) {
    if (m_offered[index]->GetValue().Kind == kind) {
      return true;
    }
  }
  return false;
}

void zorynth::SkillChoiceComponent::RemovePoolIndex(
    int (&indices)[SkillPool::MaxSkills], int &count, int poolIndex) {
  for (int index = 0; index < count; index++) {
    if (indices[index] == poolIndex) {
      count--;
      indices[index] = indices[count];
      return;
    }
  }
}

void zorynth::SkillChoiceComponent::ClearOffer() {
  for (int index = 0; index < m_offeredCount; index++) {
    m_offered[index].Reset();
  }
  m_offeredCount = 0;
}

void zorynth::SkillChoiceComponent::PublishOffer() {
  for (int slot = 0; slot < MaxOfferedSkills; slot++) {
    PublishOfferSlot(slot);
  }
}

void zorynth::SkillChoiceComponent::PublishOfferSlot(int slot) {
  if (!m_offerNameSources[slot].IsValid()) {
    return;
  }
  if (slot >= m_offeredCount) {
    m_offerNameSources[slot]->Set({});
    m_offerDescriptionSources[slot]->Set({});
    m_offerIconSources[slot]->Set({});
    m_offerIconAreaSources[slot]->Set({});
    m_offerVisibleSources[slot]->Set(false);
    return;
  }
  const Skill &skill = m_offered[slot]->GetValue();
  m_offerNameSources[slot]->Set(skill.Name);
  m_offerDescriptionSources[slot]->Set(skill.Description);
  m_offerIconSources[slot]->Set(skill.Icon);
  m_offerIconAreaSources[slot]->Set(skill.IconArea);
  m_offerVisibleSources[slot]->Set(true);
}
