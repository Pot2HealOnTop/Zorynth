#ifndef __EXPERIENCE_COMPONENT
#define __EXPERIENCE_COMPONENT

#include "core/Component.h"

namespace zorynth {
class ExperienceComponent : public Component {
public:
  explicit ExperienceComponent(Handle<Entity> owner);

  void Initialize(const GameContext &context) override;
  void Update(const GameContext &context) override;
  void CleanUp(const GameContext &context) override;
  void Describe(FieldVisitor &visitor) override;

  void AddExperience(int amount);

  int GetLevel() const { return m_level; }
  int GetExperience() const { return m_experience; }
  int GetRequiredExperience() const;
  float GetProgress() const;

  void SetBaseRequiredExperience(int experience);
  int GetBaseRequiredExperience() const { return m_baseRequiredExperience; }

  void SetRequiredExperienceGrowth(int growth);
  int GetRequiredExperienceGrowth() const { return m_requiredExperienceGrowth; }

private:
  int m_level = 1;
  int m_experience = 0;
  int m_baseRequiredExperience = 5;
  int m_requiredExperienceGrowth = 5;
};
} // namespace zorynth

#endif // __EXPERIENCE_COMPONENT
