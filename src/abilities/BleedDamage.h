#ifndef __BLEED_DAMAGE
#define __BLEED_DAMAGE

#include "abilities/DirectDamage.h"

namespace zorynth {
class BleedDamage : public Damage {
public:
  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override { return m_hit.GetAmount(); }
  void SetAmount(float amount) override { m_hit.SetAmount(amount); }

  void SetTickRatio(float tickRatio);
  float GetTickRatio() const { return m_tickRatio; }

private:
  DirectDamage m_hit;
  float m_tickRatio = 0.25f;
};
} // namespace zorynth

#endif // __BLEED_DAMAGE
