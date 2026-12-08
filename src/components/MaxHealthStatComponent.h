#ifndef __MAX_HEALTH_STAT_COMPONENT
#define __MAX_HEALTH_STAT_COMPONENT

#include "components/StatsWatcher.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class HealthComponent;

class MaxHealthStatComponent : public Component {
public:
  explicit MaxHealthStatComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

private:
  Handle<HealthComponent> m_health;
  float m_base = 0.f;
  StatsWatcher m_watcher;
};
} // namespace zorynth

#endif // __MAX_HEALTH_STAT_COMPONENT
