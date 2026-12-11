#ifndef __SCALE_WITH_PLAYER_LEVEL_COMPONENT
#define __SCALE_WITH_PLAYER_LEVEL_COMPONENT

#include "components/StatsComponent.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "data/DataSourceHandle.h"

namespace zorynth {
class ScaleWithPlayerLevelComponent : public Component {
public:
  explicit ScaleWithPlayerLevelComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetStats(Handle<StatsComponent> stats);
  Handle<StatsComponent> GetStats() { return m_stats; }
  void SetHealthPerLevel(float healthPerLevel);
  float GetHealthPerLevel() const { return m_healthPerLevel; }
  void SetDamagePerLevel(float damagePerLevel);
  float GetDamagePerLevel() const { return m_damagePerLevel; }
  void SetSpeedPerLevel(float speedPerLevel);
  float GetSpeedPerLevel() const { return m_speedPerLevel; }
  void SetMaxSpeedMultiplier(float maxSpeedMultiplier);
  float GetMaxSpeedMultiplier() const { return m_maxSpeedMultiplier; }
  void SetFollowingLevel(bool isFollowingLevel) {
    m_isFollowingLevel = isFollowingLevel;
  }
  bool IsFollowingLevel() const { return m_isFollowingLevel; }

private:
  int ReadLevelsAboveFirst() const;
  void AddModifiers(int levelsAboveFirst);
  void RemoveModifiers();
  void RemoveModifier(int &modifier);
  float ComputeSpeedMultiplier(float levels) const;
  static void CheckNotNegative(float value, const char *message);

  Handle<StatsComponent> m_stats;
  float m_healthPerLevel = 0.f;
  float m_damagePerLevel = 0.f;
  float m_speedPerLevel = 0.f;
  float m_maxSpeedMultiplier = 1.5f;
  bool m_isFollowingLevel = false;
  ValueDataSourceHandle<float> m_level;
  int m_appliedLevelsAboveFirst = 0;
  int m_healthModifier = StatsComponent::NoModifier;
  int m_damageModifier = StatsComponent::NoModifier;
  int m_speedModifier = StatsComponent::NoModifier;
};
} // namespace zorynth

#endif // __SCALE_WITH_PLAYER_LEVEL_COMPONENT
