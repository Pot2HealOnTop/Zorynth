#ifndef __DEBUG_CHEAT_COMPONENT
#define __DEBUG_CHEAT_COMPONENT

#include "components/StatsComponent.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class ExperienceComponent;
class HealthComponent;

class DebugCheatComponent : public Component {
public:
  static constexpr float OneShotDamageMultiplier = 1000.f;

  explicit DebugCheatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  void SetExperience(Handle<ExperienceComponent> experience);
  Handle<ExperienceComponent> GetExperience() { return m_experience; }
  void SetStats(Handle<StatsComponent> stats);
  Handle<StatsComponent> GetStats() { return m_stats; }

  void ToggleInvincible();
  void ToggleOneShot();
  void LevelUp();
  void FullHeal();

private:
  void RemoveOneShot();

  Handle<HealthComponent> m_health;
  Handle<ExperienceComponent> m_experience;
  Handle<StatsComponent> m_stats;
  int m_oneShotModifier = StatsComponent::NoModifier;
};
} // namespace zorynth

#endif // __DEBUG_CHEAT_COMPONENT
