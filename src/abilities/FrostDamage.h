#ifndef __FROST_DAMAGE
#define __FROST_DAMAGE

#include "abilities/DirectDamage.h"
#include <SFML/Graphics/Color.hpp>
#include <SFML/System/Time.hpp>

namespace zorynth {
class FrostDamage : public Damage {
public:
  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override { return m_hit.GetAmount(); }
  void SetAmount(float amount) override { m_hit.SetAmount(amount); }

  void SetDuration(sf::Time duration);
  sf::Time GetDuration() const { return m_duration; }

  void SetSpeedMultiplier(float speedMultiplier);
  float GetSpeedMultiplier() const { return m_speedMultiplier; }

private:
  void Freeze(Handle<HealthComponent> health);

  DirectDamage m_hit;
  sf::Time m_duration = sf::seconds(1.5f);
  float m_speedMultiplier = 0.5f;
  sf::Color m_tint{170, 220, 255};
};
} // namespace zorynth

#endif // __FROST_DAMAGE
