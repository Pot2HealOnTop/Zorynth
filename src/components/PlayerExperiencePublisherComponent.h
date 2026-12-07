#ifndef __PLAYER_EXPERIENCE_PUBLISHER_COMPONENT
#define __PLAYER_EXPERIENCE_PUBLISHER_COMPONENT

#include "core/Component.h"
#include "core/Handle.h"
#include "data/DataSourceHandle.h"

namespace zorynth {
class ExperienceComponent;

class PlayerExperiencePublisherComponent : public Component {
public:
  explicit PlayerExperiencePublisherComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void SetExperience(Handle<ExperienceComponent> experience);
  Handle<ExperienceComponent> GetExperience() { return m_experience; }
  Handle<const ExperienceComponent> GetExperience() const {
    return m_experience;
  }

private:
  void Publish();

  Handle<ExperienceComponent> m_experience;
  ValueDataSourceHandle<float> m_levelSource;
  ValueDataSourceHandle<float> m_experienceSource;
  ValueDataSourceHandle<float> m_requiredExperienceSource;
};
} // namespace zorynth

#endif // __PLAYER_EXPERIENCE_PUBLISHER_COMPONENT
