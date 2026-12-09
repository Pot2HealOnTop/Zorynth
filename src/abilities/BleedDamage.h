#ifndef __BLEED_DAMAGE
#define __BLEED_DAMAGE

#include "abilities/DirectDamage.h"
#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include <SFML/System/Time.hpp>

namespace zorynth {
class BleedDamage : public Damage {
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

private:
  void StartBleeding(Handle<HealthComponent> health);

  DirectDamage m_hit;
  float m_tickRatio = 0.25f;
  AssetHandle<EntityAsset> m_drip;
  sf::Time m_duration = sf::seconds(2.f);
  sf::Time m_tickInterval = sf::seconds(0.25f);
};
} // namespace zorynth

#endif // __BLEED_DAMAGE
