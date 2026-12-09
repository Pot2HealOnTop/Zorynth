#ifndef __LIGHTNING_DAMAGE
#define __LIGHTNING_DAMAGE

#include "abilities/DirectDamage.h"
#include "assets/AssetHandle.h"
#include "assets/EntityAsset.h"
#include <cstdint>

namespace zorynth {
class Entity;

class LightningDamage : public Damage {
public:
  static constexpr int MaxBounces = 16;

  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override { return m_hit.GetAmount(); }
  void SetAmount(float amount) override { m_hit.SetAmount(amount); }

  void SetBounceCount(int bounceCount);
  int GetBounceCount() const { return m_bounceCount; }

  void SetBounceRadius(float bounceRadius);
  float GetBounceRadius() const { return m_bounceRadius; }

private:
  void BounceAround(Entity &struck);
  void SpawnParticles(Entity &target);

  DirectDamage m_hit;
  AssetHandle<EntityAsset> m_particles;
  std::uint32_t m_channelMask = 0;
  int m_bounceCount = 3;
  float m_bounceRadius = 120.f;
};
} // namespace zorynth

#endif // __LIGHTNING_DAMAGE
