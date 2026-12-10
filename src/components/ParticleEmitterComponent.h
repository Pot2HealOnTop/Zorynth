#ifndef __PARTICLE_EMITTER_COMPONENT
#define __PARTICLE_EMITTER_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/ParticleEffect.h"
#include "core/Component.h"
#include "core/Handle.h"
#include <SFML/System/Time.hpp>
#include <SFML/System/Vector2.hpp>

namespace zorynth {
class Transform;

class ParticleEmitterComponent : public Component {
public:
  explicit ParticleEmitterComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetTransform(Handle<Transform> transform);
  Handle<Transform> GetTransform() { return m_transform; }
  Handle<const Transform> GetTransform() const { return m_transform; }

  void SetEffect(const AssetHandle<ParticleEffectAsset> &effect) {
    m_effect = effect;
  }
  const AssetHandle<ParticleEffectAsset> &GetEffect() const { return m_effect; }

  void SetCore(const AssetHandle<ParticleEffectAsset> &core) { m_core = core; }
  const AssetHandle<ParticleEffectAsset> &GetCore() const { return m_core; }

  void SetInterval(sf::Time interval);
  sf::Time GetInterval() const { return m_interval; }

  void SetDirection(sf::Vector2f direction) { m_direction = direction; }
  sf::Vector2f GetDirection() const { return m_direction; }

private:
  void Emit();

  Handle<Transform> m_transform;
  AssetHandle<ParticleEffectAsset> m_effect;
  AssetHandle<ParticleEffectAsset> m_core;
  sf::Time m_interval = sf::seconds(0.2f);
  sf::Vector2f m_direction{0.f, -1.f};
  sf::Time m_sinceEmit = sf::Time::Zero;
};
} // namespace zorynth

#endif // __PARTICLE_EMITTER_COMPONENT
