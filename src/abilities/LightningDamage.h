#ifndef __LIGHTNING_DAMAGE
#define __LIGHTNING_DAMAGE

#include "abilities/DirectDamage.h"
#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include <SFML/System/Vector2.hpp>
#include <cstdint>

namespace zorynth {
class Entity;
class World;

class LightningDamage : public Damage {
public:
  static constexpr int MaxBounces = 16;
  static constexpr int MaxArcSteps = 32;

  bool Apply(Handle<HealthComponent> health, sf::Vector2f direction) override;
  void Describe(FieldVisitor &visitor) override;

  float GetAmount() const override { return m_hit.GetAmount(); }
  void SetAmount(float amount) override { m_hit.SetAmount(amount); }

  void SetBounceCount(int bounceCount);
  int GetBounceCount() const { return m_bounceCount; }

  void SetBounceRadius(float bounceRadius);
  float GetBounceRadius() const { return m_bounceRadius; }

  void SetArcSpacing(float arcSpacing);
  float GetArcSpacing() const { return m_arcSpacing; }

  void SetArcJitter(float arcJitter);
  float GetArcJitter() const { return m_arcJitter; }

private:
  void BounceAround(Entity &struck);
  void SpawnParticles(Entity &target);
  void SpawnArc(World &world, sf::Vector2f from, sf::Vector2f to);
  void SpawnBurst(World &world, const AssetHandle<ParticleEffectAsset> &effect,
                  sf::Vector2f position);

  DirectDamage m_hit;
  AssetHandle<ParticleEffectAsset> m_particles;
  AssetHandle<ParticleEffectAsset> m_arc;
  std::uint32_t m_channelMask = 0;
  int m_bounceCount = 3;
  float m_bounceRadius = 120.f;
  float m_arcSpacing = 14.f;
  float m_arcJitter = 10.f;
};
} // namespace zorynth

#endif // __LIGHTNING_DAMAGE
