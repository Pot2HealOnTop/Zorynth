#ifndef __SLOW_MOTION_ON_COMBO_COMPONENT
#define __SLOW_MOTION_ON_COMBO_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class AttackComponent;
class TimeScaler;

struct SlowMotionTier {
  int MinHits = 1;
  float Scale = 1.f;
  sf::Time Duration = sf::seconds(0.2f);

  void Describe(FieldVisitor &visitor);
};

class SlowMotionOnComboComponent : public Component {
public:
  static constexpr int MaxTiers = 4;

  explicit SlowMotionOnComboComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetAttack(Handle<AttackComponent> attack);
  Handle<AttackComponent> GetAttack() { return m_attack; }
  Handle<const AttackComponent> GetAttack() const { return m_attack; }

private:
  const SlowMotionTier *FindTier(int hitCount) const;

  Handle<AttackComponent> m_attack;
  SlowMotionTier m_tiers[MaxTiers]{};
  int m_tierCount = 0;
  bool m_wasAttacking = false;
  TimeScaler *m_time = nullptr;
};
} // namespace zorynth

#endif // __SLOW_MOTION_ON_COMBO_COMPONENT
