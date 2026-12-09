#ifndef __DAMAGE_OVER_TIME
#define __DAMAGE_OVER_TIME

#include "abilities/DirectDamage.h"
#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class DamageOverTimeComponent;
class Entity;

class DamageOverTime : public Damage {
public:
  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override { return m_hit.GetAmount(); }
  void SetAmount(float amount) override { m_hit.SetAmount(amount); }

  void SetTickRatio(float tickRatio);
  float GetTickRatio() const { return m_tickRatio; }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

  void SetTickInterval(sf::Time tickInterval);
  sf::Time GetTickInterval() const { return m_tickInterval; }

protected:
  virtual Handle<DamageOverTimeComponent> FindOrAddEffect(Entity &target);

private:
  void StartEffect(Handle<HealthComponent> health);

  DirectDamage m_hit;
  float m_tickRatio = 0.25f;
  AssetHandle<ParticleEffectAsset> m_particles;
  sf::Time m_duration = sf::seconds(2.f);
  sf::Time m_tickInterval = sf::seconds(0.25f);
};
} // namespace zorynth

#endif // __DAMAGE_OVER_TIME
