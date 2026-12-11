#ifndef __PLAY_SOUND_ON_SHOT_COMPONENT
#define __PLAY_SOUND_ON_SHOT_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class ShootWhileStoppedComponent;

class PlaySoundOnShotComponent : public Component {
public:
  explicit PlaySoundOnShotComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetShooter(Handle<ShootWhileStoppedComponent> shooter);
  void SetSound(const AssetHandle<SoundAsset> &sound) { m_sound = sound; }

private:
  Handle<ShootWhileStoppedComponent> m_shooter;
  AssetHandle<SoundAsset> m_sound;
  int m_playedCount = 0;
};
} // namespace zorynth

#endif // __PLAY_SOUND_ON_SHOT_COMPONENT
