#ifndef __BOSS_HEALTH_PUBLISHER_COMPONENT
#define __BOSS_HEALTH_PUBLISHER_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "data/DataSourceHandle.h"

namespace zorynth {
class HealthComponent;

class BossHealthPublisherComponent : public Component {
public:
  explicit BossHealthPublisherComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }

private:
  void Publish();

  Handle<HealthComponent> m_health;
  ValueDataSourceHandle<float> m_healthSource;
  ValueDataSourceHandle<float> m_maxHealthSource;
  ValueDataSourceHandle<bool> m_activeSource;
};
} // namespace zorynth

#endif // __BOSS_HEALTH_PUBLISHER_COMPONENT
