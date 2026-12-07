#ifndef __HEALTH_COMPONENT
#define __HEALTH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class HealthComponent : public Component {
public:
  static constexpr int MaxListeners = 4;

  HealthComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  float GetHealth() const;
  void SetHealth(float health);

  float GetMaxHealth() const;
  void SetMaxHealth(float maxHealth);

  float GetHealthPercentage() const;

  bool IsDead() const { return m_isDead; }

  void Subscribe(Handle<ZObject> listener);
  void Unsubscribe(Handle<ZObject> listener);

private:
  void NotifyDeath();

  float m_health;
  float m_maxHealth;
  bool m_isDead = false;
  Handle<ZObject> m_listeners[MaxListeners]{};
  int m_listenerCount = 0;
};
} // namespace zorynth

#endif // __HEALTH_COMPONENT
