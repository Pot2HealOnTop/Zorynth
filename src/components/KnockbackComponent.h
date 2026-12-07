#ifndef __KNOCKBACK_COMPONENT
#define __KNOCKBACK_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class MovementComponent;

class KnockbackComponent : public Component, public IHealthListener {
public:
  explicit KnockbackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetMovement(Handle<MovementComponent> movement);
  Handle<MovementComponent> GetMovement() { return m_movement; }
  Handle<const MovementComponent> GetMovement() const { return m_movement; }

  void SetResistance(float resistance);
  float GetResistance() const { return m_resistance; }

private:
  Handle<HealthComponent> m_health;
  Handle<MovementComponent> m_movement;
  float m_resistance = 0.f;
};
} // namespace zorynth

#endif // __KNOCKBACK_COMPONENT
