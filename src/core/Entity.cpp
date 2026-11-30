#include "core/Entity.h"
#include "core/Component.h"
#include "core/GameContext.h"
#include "core/World.h"
#include "core/Fatal.h"

void zorynth::Entity::Initialize(const GameContext &context) {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    if (m_components[index].IsValid()) {
      m_components[index].Get().Initialize(context);
    }
  }
  Initialize_impl(context);
}

void zorynth::Entity::Update(const GameContext &context) {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    if (m_components[index].IsValid()) {
      m_components[index].Get().Update(context);
    }
  }
  Update_impl(context);
}

void zorynth::Entity::Render(sf::RenderTarget &target) const {
  for (std::size_t index = 0; index < m_componentCount; index++) {
    if (m_components[index].IsValid()) {
      m_components[index].Get().Render(target);
    }
  }
}

void zorynth::Entity::CleanUp(const GameContext &context) {
  CleanUp_impl(context);
  for (std::size_t index = m_componentCount; index > 0; index--) {
    if (m_components[index - 1].IsValid()) {
      m_components[index - 1].Get().CleanUp(context);
    }
  }
  for (std::size_t index = 0; index < m_componentCount; index++) {
    m_components[index].Reset();
  }
  m_componentCount = 0;
}

bool zorynth::Entity::IsValid() const { return !m_isPendingDestroy; }

void zorynth::Entity::Destroy() { m_world.Destroy(HandleOf(*this)); }

zorynth::ZObjectRegistry &zorynth::Entity::GetObjectRegistry() {
  return m_world.GetRegistry();
}

void zorynth::Entity::Register(Handle<Component> component) {
  if (!component.IsValid() || component.Get().GetOwner() != HandleOf(*this)) {
    Fatal("Entity::Register: component not owned by this entity");
  }
  if (m_componentCount >= MaxComponents) {
    Fatal("Entity::Register: component capacity exceeded");
  }
  for (std::size_t index = 0; index < m_componentCount; index++) {
    if (component == m_components[index]) {
      Fatal("Entity::Register: component already registered");
    }
  }
  m_components[m_componentCount] = component;
  m_componentCount++;
}
