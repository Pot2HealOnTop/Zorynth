#ifndef __EXPLODE_AFTER_DELAY_COMPONENT
#define __EXPLODE_AFTER_DELAY_COMPONENT

#include "abilities/Damage.h"
#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>
#include <cstdint>
#include <memory>

namespace zorynth {
class PhysicsManager;
class Transform;

class ExplodeAfterDelayComponent : public Component {
public:
  static constexpr int MaxTargets = 64;

  explicit ExplodeAfterDelayComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  void SetDelay(sf::Time delay);
  sf::Time GetDelay() const { return m_delay; }
  void SetRadius(float radius);
  float GetRadius() const { return m_radius; }
  Damage *GetDamage() { return m_damage.get(); }

private:
  void Explode(const GameContext &context);
  void DamageTargetsAround(sf::Vector2f center);
  void SpawnParticles(sf::Vector2f center);

  Handle<Transform> m_transform;
  std::unique_ptr<Damage> m_damage;
  AssetHandle<ParticleEffectAsset> m_particles;
  AssetHandle<SoundAsset> m_sound;
  std::uint32_t m_channelMask = 0;
  sf::Time m_delay = sf::seconds(1.5f);
  float m_radius = 150.f;
  sf::Time m_elapsed = sf::Time::Zero;
  PhysicsManager *m_physics = nullptr;
};
} // namespace zorynth

#endif // __EXPLODE_AFTER_DELAY_COMPONENT
