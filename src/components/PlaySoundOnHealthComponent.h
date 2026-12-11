#ifndef __PLAY_SOUND_ON_HEALTH_COMPONENT
#define __PLAY_SOUND_ON_HEALTH_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"

namespace zorynth {
class SoundManager;

class PlaySoundOnHealthComponent : public Component, public IHealthListener {
public:
  explicit PlaySoundOnHealthComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDamaged(Handle<HealthComponent> health,
                 const DamageEvent &event) override;
  void OnDeath(Handle<HealthComponent> health) override;

  void SetHealth(Handle<HealthComponent> health);

private:
  void Play(const AssetHandle<SoundAsset> &sound);

  Handle<HealthComponent> m_health;
  AssetHandle<SoundAsset> m_damagedSound;
  AssetHandle<SoundAsset> m_deathSound;
  SoundManager *m_sounds = nullptr;
};
} // namespace zorynth

#endif // __PLAY_SOUND_ON_HEALTH_COMPONENT
