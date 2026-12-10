#ifndef __SLOW_PROJECTILE_IN_AURA_COMPONENT
#define __SLOW_PROJECTILE_IN_AURA_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class DamageAuraComponent;
class ProjectileComponent;

class SlowProjectileInAuraComponent : public Component {
public:
  explicit SlowProjectileInAuraComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetProjectile(Handle<ProjectileComponent> projectile);
  Handle<ProjectileComponent> GetProjectile() { return m_projectile; }
  void SetAura(Handle<DamageAuraComponent> aura);
  Handle<DamageAuraComponent> GetAura() { return m_aura; }
  void SetSpeedMultiplier(float speedMultiplier);
  float GetSpeedMultiplier() const { return m_speedMultiplier; }

private:
  bool IsAuraReachingTarget() const;

  Handle<ProjectileComponent> m_projectile;
  Handle<DamageAuraComponent> m_aura;
  float m_speedMultiplier = 0.3f;
  float m_baseSpeed = 0.f;
};
} // namespace zorynth

#endif // __SLOW_PROJECTILE_IN_AURA_COMPONENT
