#include "components/ExperienceComponent.h"
#include "core/ComponentType.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/IExperienceListener.h"

REGISTER_COMPONENT(ExperienceComponent);

namespace {
zorynth::IExperienceListener *AsListener(zorynth::ZObject &object) {
  return dynamic_cast<zorynth::IExperienceListener *>(&object);
}
} // namespace

zorynth::ExperienceComponent::ExperienceComponent(Handle<Entity> owner)
    : Component(owner) {}

void zorynth::ExperienceComponent::Initialize(const GameContext &) {}

void zorynth::ExperienceComponent::Update(const GameContext &) {}

void zorynth::ExperienceComponent::CleanUp(const GameContext &) {}

void zorynth::ExperienceComponent::Describe(FieldVisitor &visitor) {
  int baseRequiredExperience = m_baseRequiredExperience;
  visitor.Field("base_required_experience", baseRequiredExperience);
  SetBaseRequiredExperience(baseRequiredExperience);
  int requiredExperienceGrowth = m_requiredExperienceGrowth;
  visitor.Field("required_experience_growth", requiredExperienceGrowth);
  SetRequiredExperienceGrowth(requiredExperienceGrowth);
}

void zorynth::ExperienceComponent::AddExperience(int amount) {
  if (amount <= 0) {
    return;
  }
  m_experience += amount;
  while (m_experience >= GetRequiredExperience()) {
    m_experience -= GetRequiredExperience();
    m_level++;
    NotifyLevelUp();
  }
}

int zorynth::ExperienceComponent::GetRequiredExperience() const {
  return m_baseRequiredExperience + m_requiredExperienceGrowth * (m_level - 1);
}

float zorynth::ExperienceComponent::GetProgress() const {
  return static_cast<float>(m_experience) /
         static_cast<float>(GetRequiredExperience());
}

void zorynth::ExperienceComponent::SetBaseRequiredExperience(int experience) {
  if (experience <= 0) {
    Fatal("ExperienceComponent::SetBaseRequiredExperience: experience must be "
          "positive");
  }
  m_baseRequiredExperience = experience;
}

void zorynth::ExperienceComponent::SetRequiredExperienceGrowth(int growth) {
  if (growth < 0) {
    Fatal("ExperienceComponent::SetRequiredExperienceGrowth: growth must not "
          "be negative");
  }
  m_requiredExperienceGrowth = growth;
}

void zorynth::ExperienceComponent::Subscribe(Handle<ZObject> listener) {
  if (!listener.IsValid() || AsListener(listener.Get()) == nullptr) {
    Fatal("ExperienceComponent::Subscribe: listener does not implement "
          "IExperienceListener");
  }
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      Fatal("ExperienceComponent::Subscribe: listener already subscribed");
    }
  }
  if (m_listenerCount >= MaxListeners) {
    Fatal("ExperienceComponent::Subscribe: listener capacity exceeded");
  }
  m_listeners[m_listenerCount] = listener;
  m_listenerCount++;
}

void zorynth::ExperienceComponent::Unsubscribe(Handle<ZObject> listener) {
  for (int index = 0; index < m_listenerCount; index++) {
    if (m_listeners[index] == listener) {
      for (int next = index + 1; next < m_listenerCount; next++) {
        m_listeners[next - 1] = m_listeners[next];
      }
      m_listenerCount--;
      m_listeners[m_listenerCount].Reset();
      return;
    }
  }
  Fatal("ExperienceComponent::Unsubscribe: listener not subscribed");
}

void zorynth::ExperienceComponent::NotifyLevelUp() {
  Handle<ZObject> listeners[MaxListeners]{};
  const int listenerCount = m_listenerCount;
  for (int index = 0; index < listenerCount; index++) {
    listeners[index] = m_listeners[index];
  }
  for (int index = 0; index < listenerCount; index++) {
    if (!listeners[index].IsValid()) {
      continue;
    }
    AsListener(listeners[index].Get())->OnLevelUp(HandleOf(*this), m_level);
  }
}
