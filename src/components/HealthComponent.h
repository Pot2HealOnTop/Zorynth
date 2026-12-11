#ifndef __HEALTH_COMPONENT
#define __HEALTH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
struct DamageEvent;

class HealthComponent : public Component {
public:
  static constexpr int MaxListeners = 8;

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

  bool TakeDamage(const DamageEvent &event);

  void SetInvincibilityDuration(sf::Time duration);
  void GrantInvincibility(sf::Time duration);
  sf::Time GetInvincibilityDuration() const { return m_invincibilityDuration; }
  bool IsInvincible() const {
    return m_invincibilityRemaining > sf::Time::Zero;
  }

  bool IsDead() const { return m_isDead; }
  void SetMinHealth(float minHealth);
  float GetMinHealth() const { return m_minHealth; }
  void SetImmortal(bool isImmortal) { m_isImmortal = isImmortal; }
  bool IsImmortal() const { return m_isImmortal; }

  void Subscribe(Handle<ZObject> listener);
  void Unsubscribe(Handle<ZObject> listener);

private:
  bool ChangeHealth(float health);
  int CopyListeners(Handle<ZObject> (&listeners)[MaxListeners]) const;
  void NotifyDamaged(const DamageEvent &event);
  void NotifyDeath();

  float m_health;
  float m_maxHealth;
  bool m_isDead = false;
  sf::Time m_invincibilityDuration = sf::Time::Zero;
  sf::Time m_invincibilityRemaining = sf::Time::Zero;
  bool m_isImmortal = false;
  float m_minHealth = 0.f;
  Handle<ZObject> m_listeners[MaxListeners]{};
  int m_listenerCount = 0;
};
} // namespace zorynth

#endif // __HEALTH_COMPONENT
