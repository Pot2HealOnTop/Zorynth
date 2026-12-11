#include "components/DestroyAfterDelayComponent.h"
#include "core/ComponentType.h"
#include "core/Entity.h"
#include "core/Fatal.h"
#include "core/FieldVisitor.h"
#include "core/GameContext.h"

REGISTER_COMPONENT(DestroyAfterDelayComponent);

zorynth::DestroyAfterDelayComponent::DestroyAfterDelayComponent(
    Handle<Entity> owner)
    : Component(owner) {}

void zorynth::DestroyAfterDelayComponent::Initialize(const GameContext &) {
  m_elapsed = sf::Time::Zero;
}

void zorynth::DestroyAfterDelayComponent::Update(const GameContext &context) {
  m_elapsed += context.ElapsedTime;
  if (m_elapsed >= m_delay) {
    GetOwner().Get().Destroy();
  }
}

void zorynth::DestroyAfterDelayComponent::CleanUp(const GameContext &) {
  m_elapsed = sf::Time::Zero;
}

void zorynth::DestroyAfterDelayComponent::Describe(FieldVisitor &visitor) {
  sf::Time delay = m_delay;
  visitor.Field("delay", delay);
  SetDelay(delay);
}

void zorynth::DestroyAfterDelayComponent::SetDelay(sf::Time delay) {
  if (delay <= sf::Time::Zero) {
    Fatal("DestroyAfterDelayComponent::SetDelay: delay must be positive");
  }
  m_delay = delay;
}
