#ifndef __STATS_COMPONENT
#define __STATS_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/Stat.h"

namespace zorynth {
class StatsComponent : public Component {
public:
  static constexpr int MaxModifiers = 32;
  static constexpr int NoModifier = -1;

  explicit StatsComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  int AddModifier(Stat stat, float add, float multiply);
  void RemoveModifier(int modifier);
  float Apply(Stat stat, float base) const;
  int GetRevision() const { return m_revision; }

  static Handle<StatsComponent> FindAbove(Entity &entity);

private:
  struct Modifier {
    Stat ModifiedStat = Stat::Damage;
    float Add = 0.f;
    float Multiply = 1.f;
    bool IsUsed = false;
  };

  Modifier m_modifiers[MaxModifiers]{};
  int m_revision = 0;
};
} // namespace zorynth

#endif // __STATS_COMPONENT
