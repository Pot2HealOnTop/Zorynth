#ifndef __PLAY_SOUND_ON_LEVEL_UP_COMPONENT
#define __PLAY_SOUND_ON_LEVEL_UP_COMPONENT

#include "assets/AssetHandle.h"
#include "assets/SoundAsset.h"
#include "core/Component.h"
#include "core/Handle.h"
#include "core/IExperienceListener.h"

namespace zorynth {
class SoundManager;

class PlaySoundOnLevelUpComponent : public Component,
                                    public IExperienceListener {
public:
  explicit PlaySoundOnLevelUpComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnLevelUp(Handle<ExperienceComponent> experience, int level) override;

  void SetExperience(Handle<ExperienceComponent> experience);

private:
  Handle<ExperienceComponent> m_experience;
  AssetHandle<SoundAsset> m_sound;
  SoundManager *m_sounds = nullptr;
};
} // namespace zorynth

#endif // __PLAY_SOUND_ON_LEVEL_UP_COMPONENT
