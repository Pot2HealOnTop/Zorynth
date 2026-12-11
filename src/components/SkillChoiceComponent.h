#ifndef __SKILL_CHOICE_COMPONENT
#define __SKILL_CHOICE_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/Skill.h"
#include "assets/SkillPool.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/GlobalCommandList.h"
#include "core/Handle.h"
#include "core/IExperienceListener.h"
#include "data/DataSourceHandle.h"
#include <string>

namespace zorynth {
class ExperienceComponent;
class Transform;
class RandomGenerator;

struct OwnedPassive {
  AssetHandle<SkillAsset> Passive;
  Handle<Entity> Spawned;
};

class SkillChoiceComponent : public Component, public IExperienceListener {
public:
  static constexpr int MaxOwnedPassives = 64;
  static constexpr int MaxOfferedSkills = 3;

  explicit SkillChoiceComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnLevelUp(Handle<ExperienceComponent> experience, int level) override;
  void RequestOffer() { m_pendingOfferCount++; }

  void SetExperience(Handle<ExperienceComponent> experience);
  Handle<ExperienceComponent> GetExperience() { return m_experience; }
  Handle<const ExperienceComponent> GetExperience() const {
    return m_experience;
  }

  void SetParent(Handle<Transform> parent);
  Handle<Transform> GetParent() { return m_parent; }
  Handle<const Transform> GetParent() const { return m_parent; }

  void SetWeapon(AssetHandle<SkillAsset> weapon);
  const AssetHandle<SkillAsset> &GetWeapon() const { return m_weapon; }
  Handle<Entity> GetWeaponEntity() { return m_weaponEntity; }

  int GetOwnedPassiveCount() const { return m_ownedPassiveCount; }
  const AssetHandle<SkillAsset> &GetOwnedPassive(int index) const;
  int GetStackCount(const AssetHandle<SkillAsset> &skill) const;

  void Acquire(AssetHandle<SkillAsset> skill);
  bool Owns(const AssetHandle<SkillAsset> &skill) const;
  bool IsEligible(const AssetHandle<SkillAsset> &skill) const;

  int GetPendingOfferCount() const { return m_pendingOfferCount; }
  int GetOfferedCount() const { return m_offeredCount; }
  const AssetHandle<SkillAsset> &GetOffered(int index) const;
  void Choose(int index);

private:
  bool HoldsUpgradedWeapon() const;
  bool IsInWeaponLineage(const AssetHandle<SkillAsset> &skill) const;
  int FindOwnedPassive(const AssetHandle<SkillAsset> &skill) const;
  bool OwnsRequirements(const Skill &skill) const;
  bool IsWeaponEligible(const AssetHandle<SkillAsset> &skill) const;
  void AddOwnedPassive(AssetHandle<SkillAsset> skill, Handle<Entity> spawned);
  Handle<Entity> SpawnLinked(const AssetHandle<EntityAsset> &entity);
  void DestroyPassiveEntities();
  void ReplaceWeaponEntity();
  void DestroyWeaponEntity();
  bool ApplyPendingChoice();
  int CollectEligiblePoolIndices(int (&indices)[SkillPool::MaxSkills]) const;
  int PickWeighted(const int (&indices)[SkillPool::MaxSkills], int count,
                   RandomGenerator &random) const;
  void DrawOffer(RandomGenerator &random);
  int CollectOfferCandidates(const int (&eligible)[SkillPool::MaxSkills],
                             int eligibleCount,
                             int (&candidates)[SkillPool::MaxSkills]) const;
  bool IsKindOffered(SkillKind kind) const;
  static void RemovePoolIndex(int (&indices)[SkillPool::MaxSkills], int &count,
                              int poolIndex);
  void ClearOffer();
  void PublishOffer();
  void PublishOfferSlot(int slot);

  Handle<ExperienceComponent> m_experience;
  Handle<Transform> m_parent;
  AssetHandle<SkillAsset> m_weapon;
  Handle<Entity> m_weaponEntity;
  AssetHandle<SkillPoolAsset> m_pool;
  AssetHandle<SoundAsset> m_chooseSound;
  OwnedPassive m_ownedPassives[MaxOwnedPassives]{};
  int m_ownedPassiveCount = 0;
  GlobalCommandList m_onOffer;
  AssetHandle<SkillAsset> m_offered[MaxOfferedSkills]{};
  int m_offeredCount = 0;
  int m_pendingOfferCount = 0;
  ValueDataSourceHandle<std::string> m_offerNameSources[MaxOfferedSkills]{};
  ValueDataSourceHandle<std::string>
      m_offerDescriptionSources[MaxOfferedSkills]{};
  ValueDataSourceHandle<AssetHandle<TextureAsset>>
      m_offerIconSources[MaxOfferedSkills]{};
  ValueDataSourceHandle<sf::IntRect> m_offerIconAreaSources[MaxOfferedSkills]{};
  ValueDataSourceHandle<bool> m_offerVisibleSources[MaxOfferedSkills]{};
  ValueDataSourceHandle<int> m_chosenSource;
};
} // namespace zorynth

#endif // __SKILL_CHOICE_COMPONENT
