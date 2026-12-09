#ifndef __COOLDOWN_STAT_COMPONENT
#define __COOLDOWN_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class AttackComponent;

class CooldownStatComponent : public Component {
public:
  explicit CooldownStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetAttack(Handle<AttackComponent> attack);
  Handle<AttackComponent> GetAttack() { return m_attack; }
  Handle<const AttackComponent> GetAttack() const { return m_attack; }

private:
  Handle<AttackComponent> m_attack;
  sf::Time m_base = sf::Time::Zero;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __COOLDOWN_STAT_COMPONENT
