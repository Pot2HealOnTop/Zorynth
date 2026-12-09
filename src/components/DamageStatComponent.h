#ifndef __DAMAGE_STAT_COMPONENT
#define __DAMAGE_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AttackComponent;

class DamageStatComponent : public Component {
public:
  explicit DamageStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetSlash(Handle<AttackComponent> slash);
  Handle<AttackComponent> GetSlash() { return m_slash; }
  Handle<const AttackComponent> GetSlash() const { return m_slash; }

private:
  Handle<AttackComponent> m_slash;
  float m_base = 0.f;
  float m_finisherBase = 0.f;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __DAMAGE_STAT_COMPONENT
