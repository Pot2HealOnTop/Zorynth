#ifndef __REFLECT_ON_DAMAGED_COMPONENT
#define __REFLECT_ON_DAMAGED_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include "physics/CollisionChannel.h"
#include <cstdint>

namespace zorynth {
class ColliderComponent;
class ParticleEmitterComponent;
class ProjectileComponent;

class ReflectOnDamagedComponent : public Component, public IHealthListener {
public:
  explicit ReflectOnDamagedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  void SetProjectile(Handle<ProjectileComponent> projectile);
  Handle<ProjectileComponent> GetProjectile() { return m_projectile; }
  void SetCollider(Handle<ColliderComponent> collider);
  Handle<ColliderComponent> GetCollider() { return m_collider; }
  void SetEmitter(Handle<ParticleEmitterComponent> emitter);
  Handle<ParticleEmitterComponent> GetEmitter() { return m_emitter; }
  void SetReflectedDamage(float reflectedDamage);
  float GetReflectedDamage() const { return m_reflectedDamage; }
  bool IsReflected() const { return m_isReflected; }

private:
  void Reflect();
  void Restore();

  Handle<HealthComponent> m_health;
  Handle<ProjectileComponent> m_projectile;
  Handle<ColliderComponent> m_collider;
  Handle<ParticleEmitterComponent> m_emitter;
  std::uint32_t m_reflectedTargetChannels = 0;
  physics::CollisionChannel m_reflectedChannel =
      physics::CollisionChannel::PlayerProjectile;
  float m_reflectedDamage = 0.f;
  AssetHandle<ParticleEffectAsset> m_reflectedEffect;
  bool m_isReflected = false;
  std::uint32_t m_originalTargetChannels = 0;
  physics::CollisionChannel m_originalChannel =
      physics::CollisionChannel::Enemy;
  float m_originalDamage = 0.f;
  AssetHandle<ParticleEffectAsset> m_originalEffect;
};
} // namespace zorynth

#endif // __REFLECT_ON_DAMAGED_COMPONENT
