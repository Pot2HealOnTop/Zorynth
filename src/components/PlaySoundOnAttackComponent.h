#ifndef __PLAY_SOUND_ON_ATTACK_COMPONENT
#define __PLAY_SOUND_ON_ATTACK_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"

namespace zorynth {
class AttackComponent;
class SoundManager;

class PlaySoundOnAttackComponent : public Component {
public:
  explicit PlaySoundOnAttackComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetAttack(Handle<AttackComponent> attack);
  void SetSound(const AssetHandle<SoundAsset> &sound) { m_sound = sound; }
  void SetPriority(bool isPriority) { m_isPriority = isPriority; }

private:
  void PlaySound(SoundManager &sounds);

  Handle<AttackComponent> m_attack;
  AssetHandle<SoundAsset> m_sound;
  int m_playedCount = 0;
  bool m_isPriority = false;
};
} // namespace zorynth

#endif // __PLAY_SOUND_ON_ATTACK_COMPONENT
