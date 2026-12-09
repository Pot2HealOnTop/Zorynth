#ifndef __DAMAGE_OVER_TIME_COMPONENT
#define __DAMAGE_OVER_TIME_COMPONENT

#include "abilities/DamageOverTime.h"
#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class HealthComponent;
class Transform;

class DamageOverTimeComponent : public Component {
public:
  explicit DamageOverTimeComponent(Handle<Entity> owner);
  ~DamageOverTimeComponent() override = default;

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void Start(float damagePerTick);
  bool IsActive() const { return m_remaining > sf::Time::Zero; }

  void SetHealth(Handle<HealthComponent> health);
  void SetTransform(Handle<Transform> transform);
  void SetDuration(sf::Time duration);
  void SetTickInterval(sf::Time tickInterval);
  void SetParticles(const AssetHandle<ParticleEffectAsset> &particles) {
    m_particles = particles;
  }

private:
  void Tick();
  void SpawnParticles();

  Handle<HealthComponent> m_health;
  Handle<Transform> m_transform;
  AssetHandle<ParticleEffectAsset> m_particles;
  sf::Time m_duration = sf::seconds(2.f);
  sf::Time m_tickInterval = sf::seconds(0.25f);
  DamageOverTime m_tickDamage;
  sf::Time m_remaining = sf::Time::Zero;
  sf::Time m_sinceTick = sf::Time::Zero;
};
} // namespace zorynth

#endif // __DAMAGE_OVER_TIME_COMPONENT
