#ifndef __STAT_MODIFIER_COMPONENT
#define __STAT_MODIFIER_COMPONENT

#include "components/StatsComponent.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/Stat.h"

namespace zorynth {
class StatModifierComponent : public Component {
public:
  explicit StatModifierComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetStat(Stat stat) { m_stat = stat; }
  Stat GetStat() const { return m_stat; }

  void SetAdd(float add) { m_add = add; }
  float GetAdd() const { return m_add; }

  void SetMultiply(float multiply);
  float GetMultiply() const { return m_multiply; }

  bool IsApplied() const { return m_modifier != StatsComponent::NoModifier; }

private:
  void RemoveFromStats();

  Stat m_stat = Stat::Damage;
  float m_add = 0.f;
  float m_multiply = 1.f;
  Handle<StatsComponent> m_stats;
  int m_modifier = StatsComponent::NoModifier;
};
} // namespace zorynth

#endif // __STAT_MODIFIER_COMPONENT
