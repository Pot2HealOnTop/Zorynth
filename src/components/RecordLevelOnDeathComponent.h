#ifndef __RECORD_LEVEL_ON_DEATH_COMPONENT
#define __RECORD_LEVEL_ON_DEATH_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "core/IHealthListener.h"
#include "data/DataSourceHandle.h"

namespace zorynth {
class ExperienceComponent;

class RecordLevelOnDeathComponent : public Component, public IHealthListener {
public:
  explicit RecordLevelOnDeathComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void OnDeath(Handle<HealthComponent> health) override;

  void SetHealth(Handle<HealthComponent> health);
  Handle<HealthComponent> GetHealth() { return m_health; }
  Handle<const HealthComponent> GetHealth() const { return m_health; }

  void SetExperience(Handle<ExperienceComponent> experience);
  Handle<ExperienceComponent> GetExperience() { return m_experience; }
  Handle<const ExperienceComponent> GetExperience() const {
    return m_experience;
  }

private:
  Handle<HealthComponent> m_health;
  Handle<ExperienceComponent> m_experience;
  ValueDataSourceHandle<float> m_reachedLevelSource;
};
} // namespace zorynth

#endif // __RECORD_LEVEL_ON_DEATH_COMPONENT
