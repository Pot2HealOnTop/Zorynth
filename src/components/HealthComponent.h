#ifndef __HEALTH_COMPONENT
#define __HEALTH_COMPONENT

#include "core/Component.h"

namespace zorynth {
class HealthComponent : public Component {
public:
  HealthComponent(Handle<Entity> owner);

  float GetHealth() const;
  void SetHealth(float health);

  float GetMaxHealth() const;
  void SetMaxHealth(float maxHealth);

  float GetHealthPercentage() const;

private:
  float m_health;
  float m_maxHealth;
};
} // namespace zorynth

#endif // __HEALTH_COMPONENT
