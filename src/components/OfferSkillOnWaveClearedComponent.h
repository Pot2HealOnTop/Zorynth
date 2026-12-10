#ifndef __OFFER_SKILL_ON_WAVE_CLEARED_COMPONENT
#define __OFFER_SKILL_ON_WAVE_CLEARED_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IWaveListener.h"

namespace zorynth {
class SkillChoiceComponent;

class OfferSkillOnWaveClearedComponent : public Component,
                                         public IWaveListener {
public:
  explicit OfferSkillOnWaveClearedComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnWaveCleared(Handle<WaveSpawnerComponent> spawner,
                     int waveIndex) override;

  void SetSpawner(Handle<WaveSpawnerComponent> spawner);
  Handle<WaveSpawnerComponent> GetSpawner() { return m_spawner; }
  void SetChoice(Handle<SkillChoiceComponent> choice) { m_choice = choice; }
  Handle<SkillChoiceComponent> GetChoice() { return m_choice; }

private:
  Handle<WaveSpawnerComponent> m_spawner;
  Handle<SkillChoiceComponent> m_choice;
};
} // namespace zorynth

#endif // __OFFER_SKILL_ON_WAVE_CLEARED_COMPONENT
